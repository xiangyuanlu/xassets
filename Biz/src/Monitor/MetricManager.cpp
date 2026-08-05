#include <XAssets/Biz/Monitor/MetricManager.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <limits>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace xassets {
namespace biz {

namespace {

constexpr std::uint32_t kSpoolMagic = 0x58414D51;
constexpr std::uint8_t kRecordAdd = 1;
constexpr std::uint8_t kRecordAck = 2;
constexpr std::uint8_t kRecordDelete = 3;
constexpr std::size_t kSpoolHardLimit = 8 * 1024 * 1024;
constexpr std::size_t kSpoolCompactTarget = 6 * 1024 * 1024;
const char* kSpoolDir = "/xbrother/data/breakpoint";
const char* kSpoolPath = "/xbrother/data/breakpoint/metric_spool.bin";

#pragma pack(push, 1)
struct SpoolHeader {
  std::uint32_t magic;
  std::uint8_t type;
  std::uint8_t reserved[3];
  std::uint32_t payloadSize;
};
#pragma pack(pop)

template <typename T>
void Put(std::vector<char>& data, const T& value) {
  const char* begin = reinterpret_cast<const char*>(&value);
  data.insert(data.end(), begin, begin + sizeof(T));
}

void PutString(std::vector<char>& data, const std::string& value) {
  std::uint32_t size = static_cast<std::uint32_t>(value.size());
  Put(data, size);
  data.insert(data.end(), value.begin(), value.end());
}

template <typename T>
bool Get(const std::vector<char>& data, std::size_t& offset, T& value) {
  if (offset + sizeof(T) > data.size()) {
    return false;
  }
  std::memcpy(&value, data.data() + offset, sizeof(T));
  offset += sizeof(T);
  return true;
}

bool GetString(const std::vector<char>& data, std::size_t& offset,
               std::string& value) {
  std::uint32_t size = 0;
  if (!Get(data, offset, size) || size > 1024 * 1024 ||
      offset + size > data.size()) {
    return false;
  }
  value.assign(data.data() + offset, size);
  offset += size;
  return true;
}

bool WriteAll(int fd, const char* data, std::size_t size) {
  std::size_t written = 0;
  while (written < size) {
    ssize_t result = write(fd, data + written, size - written);
    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    if (result == 0) {
      return false;
    }
    written += static_cast<std::size_t>(result);
  }
  return true;
}

std::vector<char> SerializeAdd(const MetricManager::BreakpointRecord& record) {
  std::vector<char> payload;
  Put(payload, record.sequence);
  Put(payload, record.created);
  Put(payload, record.requiredMask);
  Put(payload, record.ackedMask);
  std::uint32_t metricTime = record.metric->Time();
  std::int32_t state = record.metric->State();
  Put(payload, metricTime);
  Put(payload, state);
  PutString(payload, record.metric->GetFullId());
  PutString(payload, record.metric->ValueTxt());
  PutString(payload, record.metric->valueType());
  PutString(payload, record.metric->GetIndexId());
  return payload;
}

bool AppendRecords(
    const char* path,
    const std::vector<std::pair<std::uint8_t, std::vector<char>>>& records) {
  int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0660);
  if (fd < 0) {
    return false;
  }
  bool success = true;
  for (const auto& record : records) {
    SpoolHeader header{kSpoolMagic, record.first, {0, 0, 0},
                       static_cast<std::uint32_t>(record.second.size())};
    if (!WriteAll(fd, reinterpret_cast<const char*>(&header), sizeof(header)) ||
        !WriteAll(fd, record.second.data(), record.second.size())) {
      success = false;
      break;
    }
  }
  success = success && fsync(fd) == 0;
  close(fd);
  return success;
}

bool AppendRecord(const char* path, std::uint8_t type,
                  const std::vector<char>& payload) {
  return AppendRecords(path, {{type, payload}});
}

std::uint64_t NowSeconds() {
  return static_cast<std::uint64_t>(std::time(nullptr));
}

}  // namespace

MetricManager::MetricManager() {
  mkdir(kSpoolDir, 0770);
  LoadBreakpoint();
  schedulerThread = std::thread(&MetricManager::Scheduler, this);
}

MetricManager::~MetricManager() {
  running = false;
  if (schedulerThread.joinable()) {
    schedulerThread.join();
  }
}

MetricManager& MetricManager::GetInstance() {
  static MetricManager mm;
  return mm;
}

void MetricManager::PushAllMetric() {
  std::vector<shared_ptr<Metric>> metrics;
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    for (const auto& item : metricsAll) {
      metrics.push_back(item.second->Clone());
    }
  }
  std::unique_lock<std::mutex> queueLock(mtxMq);
  for (auto& weakQueue : mqArray) {
    if (auto queue = weakQueue.lock()) {
      queue->ClearMetric();
      for (const auto& metric : metrics) {
        queue->AddMetric(metric->Clone());
      }
    }
  }
}

void MetricManager::PushAllMetric(
    const shared_ptr<MetricQueue>& targetQueue) {
  if (targetQueue == nullptr) {
    return;
  }

  std::vector<shared_ptr<Metric>> metrics;
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    for (const auto& item : metricsAll) {
      metrics.push_back(item.second->Clone());
    }
  }

  targetQueue->ClearMetric();
  for (const auto& metric : metrics) {
    targetQueue->AddMetric(metric);
  }
}

void MetricManager::DispatchMetric(const shared_ptr<Metric>& metric) {
  auto dispatched = metric->Clone();
  dispatched->SetDeliveryId(AllocateDeliveryId());

  std::unique_lock<std::mutex> lock(mtxMq);
  for (auto& weakQueue : mqArray) {
    if (auto queue = weakQueue.lock()) {
      queue->AddMetric(dispatched);
    }
  }
}

int MetricManager::AddMetric(shared_ptr<Metric> metric) {
  if (metric == nullptr || metric->ID().empty()) {
    return -1;
  }

  bool shouldDispatch = true;
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    const auto metricId = metric->ID();
    const auto previous = metricsAll.find(metricId);
    if (previous != metricsAll.end() && previous->second != nullptr) {
      shouldDispatch = metric->ShouldDispatchAfter(*previous->second);
    }
    metricsAll[metricId] = metric->Clone();
  }

  if (!shouldDispatch) {
    return 0;
  }

  DispatchMetric(metric);
  return 0;
}

int MetricManager::AddTelemetry(shared_ptr<Telemetry> telemetry) {
  if (mpTelemetry.count(telemetry->ID()) > 0) {
    return -1;
  }

  mpTelemetry[telemetry->ID()] = telemetry;
  std::unique_lock<std::mutex> lock(mtxMq);
  for (auto& weakQueue : mqArray) {
    if (auto queue = weakQueue.lock()) {
      queue->AddTelemetry(telemetry);
    }
  }
  return 0;
}

int MetricManager::DelTelemetry(shared_ptr<Telemetry> telemetry) {
  if (mpTelemetry.count(telemetry->ID()) == 0) {
    return -1;
  }
  {
    std::unique_lock<std::mutex> lock(mtxMq);
    for (auto& weakQueue : mqArray) {
      if (auto queue = weakQueue.lock()) {
        queue->DelTelemetry(telemetry);
      }
    }
  }
  mpTelemetry.erase(telemetry->ID());
  return 0;
}

std::vector<shared_ptr<Telemetry>> MetricManager::GetAllTelemetry() {
  std::vector<shared_ptr<Telemetry>> result;
  for (const auto& item : mpTelemetry) {
    result.push_back(item.second);
  }
  return result;
}

std::vector<std::shared_ptr<Metric>> MetricManager::GetAllMetric() {
  std::vector<shared_ptr<Metric>> result;
  std::unique_lock<std::mutex> lock(mtxMetricsAll);
  for (const auto& item : metricsAll) {
    result.push_back(item.second->Clone());
  }
  return result;
}

shared_ptr<MetricQueue> MetricManager::AddMetricQueue() {
  std::unique_lock<std::mutex> lock(mtxMq);
  for (auto& weakQueue : mqArray) {
    if (weakQueue.lock() == nullptr) {
      auto queue = make_shared<MetricQueue>();
      weakQueue = queue;
      return queue;
    }
  }
  return nullptr;
}

void MetricManager::ConfigureMqttPolicy(int enabled, int retentionHours,
                                        int pushUnchanged,
                                        int intervalMinutes,
                                        std::uint8_t activeNorthMask) {
  pushUnchangedEnabled.store(pushUnchanged == 1);
  pushIntervalSeconds.store(std::max(1, intervalMinutes) * 60);

  std::unique_lock<std::mutex> lock(mtxBreakpoint);
  breakPoint = enabled == 1 ? 1 : 0;
  continueTimeHours = std::max(1, retentionHours);
  northMask = activeNorthMask;

  std::vector<std::uint64_t> completed;
  for (auto& item : breakpointRecords) {
    item.second.requiredMask &= northMask;
    if ((item.second.ackedMask & item.second.requiredMask) ==
        item.second.requiredMask) {
      completed.push_back(item.first);
    }
  }
  for (auto sequence : completed) {
    AppendDelete(sequence);
    breakpointRecords.erase(sequence);
  }
  if (!breakPoint) {
    breakpointRecords.clear();
    CompactBreakpoint(false);
  }
}

int MetricManager::GetPushIntervalSeconds() const {
  if (!pushUnchangedEnabled.load()) {
    return std::numeric_limits<int>::max();
  }
  return pushIntervalSeconds.load();
}

void MetricManager::Scheduler() {
  while (running) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    const std::uint64_t now = NowSeconds();

    std::unique_lock<std::mutex> lock(mtxBreakpoint);
    ExpireBreakpoint(now);
  }
}

std::uint64_t MetricManager::AllocateDeliveryId() {
  std::unique_lock<std::mutex> lock(mtxBreakpoint);
  if (!breakPoint || northMask == 0) {
    return 0;
  }
  return nextSequence++;
}

void MetricManager::PersistMetricsForNorth(
    std::uint8_t northBit,
    const std::vector<std::shared_ptr<Metric>>& metrics) {
  std::unique_lock<std::mutex> lock(mtxBreakpoint);
  if (!breakPoint || !(northMask & northBit)) {
    return;
  }

  std::map<std::uint64_t, BreakpointRecord> updates;
  for (const auto& metric : metrics) {
    if (metric == nullptr || metric->DeliveryId() == 0) {
      continue;
    }

    const auto sequence = metric->DeliveryId();
    auto update = updates.find(sequence);
    if (update == updates.end()) {
      auto existing = breakpointRecords.find(sequence);
      if (existing != breakpointRecords.end()) {
        update = updates.emplace(sequence, existing->second).first;
      } else {
        BreakpointRecord record;
        record.sequence = sequence;
        record.created = NowSeconds();
        record.metric = metric->Clone(sequence);
        update = updates.emplace(sequence, std::move(record)).first;
      }
    }

    auto& record = update->second;
    if (record.requiredMask & northBit) {
      continue;
    }
    record.requiredMask |= northBit;
  }

  std::vector<std::pair<std::uint8_t, std::vector<char>>> records;
  for (const auto& update : updates) {
    auto existing = breakpointRecords.find(update.first);
    if (existing != breakpointRecords.end() &&
        existing->second.requiredMask == update.second.requiredMask) {
      continue;
    }
    records.push_back({kRecordAdd, SerializeAdd(update.second)});
  }
  if (records.empty()) {
    return;
  }
  if (!AppendRecords(kSpoolPath, records)) {
    SPDLOG_ERROR("mqtt breakpoint append failed northBit:{} metrics:{}",
                 static_cast<int>(northBit), records.size());
    return;
  }
  for (const auto& update : updates) {
    breakpointRecords[update.first] = update.second;
  }
  CompactBreakpoint(true);
}

std::vector<std::shared_ptr<Metric>> MetricManager::GetPendingMetrics(
    std::uint8_t northBit, std::size_t maxCount) {
  std::vector<std::shared_ptr<Metric>> result;
  std::unique_lock<std::mutex> lock(mtxBreakpoint);
  ExpireBreakpoint(NowSeconds());
  if (!breakPoint || !(northMask & northBit)) {
    return result;
  }
  for (const auto& item : breakpointRecords) {
    const auto& record = item.second;
    if ((record.requiredMask & northBit) &&
        !(record.ackedMask & northBit)) {
      result.push_back(record.metric->Clone(record.sequence));
      if (result.size() >= maxCount) {
        break;
      }
    }
  }
  return result;
}

void MetricManager::AckMetrics(
    std::uint8_t northBit,
    const std::vector<std::uint64_t>& deliveryIds) {
  std::unique_lock<std::mutex> lock(mtxBreakpoint);
  std::unordered_set<std::uint64_t> uniqueIds(deliveryIds.begin(),
                                               deliveryIds.end());
  std::vector<std::pair<std::uint64_t, std::uint8_t>> acknowledgments;
  std::vector<std::uint64_t> completed;
  for (auto sequence : uniqueIds) {
    auto item = breakpointRecords.find(sequence);
    if (item == breakpointRecords.end() ||
        !(item->second.requiredMask & northBit)) {
      continue;
    }
    item->second.ackedMask |= northBit;
    acknowledgments.push_back({sequence, item->second.ackedMask});
    if ((item->second.ackedMask & item->second.requiredMask) ==
        item->second.requiredMask) {
      completed.push_back(sequence);
    }
  }
  if (acknowledgments.empty()) {
    return;
  }
  if (!AppendAckBatch(acknowledgments, completed)) {
    SPDLOG_ERROR("mqtt breakpoint PUBACK batch append failed bit:{} metrics:{}",
                 static_cast<int>(northBit), acknowledgments.size());
    return;
  }
  for (auto sequence : completed) {
    breakpointRecords.erase(sequence);
  }
}

bool MetricManager::AppendAdd(const BreakpointRecord& record) {
  return AppendRecord(kSpoolPath, kRecordAdd, SerializeAdd(record));
}

bool MetricManager::AppendAck(std::uint64_t sequence,
                              std::uint8_t ackedMask) {
  std::vector<char> payload;
  Put(payload, sequence);
  Put(payload, ackedMask);
  return AppendRecord(kSpoolPath, kRecordAck, payload);
}

bool MetricManager::AppendDelete(std::uint64_t sequence) {
  std::vector<char> payload;
  Put(payload, sequence);
  return AppendRecord(kSpoolPath, kRecordDelete, payload);
}

bool MetricManager::AppendAckBatch(
    const std::vector<std::pair<std::uint64_t, std::uint8_t>>& acknowledgments,
    const std::vector<std::uint64_t>& completed) {
  std::vector<std::pair<std::uint8_t, std::vector<char>>> records;
  records.reserve(acknowledgments.size() + completed.size());
  for (const auto& acknowledgment : acknowledgments) {
    std::vector<char> payload;
    Put(payload, acknowledgment.first);
    Put(payload, acknowledgment.second);
    records.push_back({kRecordAck, std::move(payload)});
  }
  for (auto sequence : completed) {
    std::vector<char> payload;
    Put(payload, sequence);
    records.push_back({kRecordDelete, std::move(payload)});
  }
  return AppendRecords(kSpoolPath, records);
}

void MetricManager::LoadBreakpoint() {
  int fd = open(kSpoolPath, O_RDONLY);
  if (fd < 0) {
    return;
  }
  struct stat info {};
  if (fstat(fd, &info) != 0 || info.st_size <= 0 ||
      static_cast<std::size_t>(info.st_size) > kSpoolHardLimit * 2) {
    close(fd);
    return;
  }

  std::vector<char> file(static_cast<std::size_t>(info.st_size));
  std::size_t readSize = 0;
  while (readSize < file.size()) {
    ssize_t result = read(fd, file.data() + readSize, file.size() - readSize);
    if (result <= 0) {
      break;
    }
    readSize += static_cast<std::size_t>(result);
  }
  close(fd);

  std::size_t offset = 0;
  std::size_t validSize = 0;
  while (offset + sizeof(SpoolHeader) <= readSize) {
    SpoolHeader header {};
    std::memcpy(&header, file.data() + offset, sizeof(header));
    if (header.magic != kSpoolMagic ||
        header.payloadSize > kSpoolHardLimit ||
        offset + sizeof(header) + header.payloadSize > readSize) {
      break;
    }
    offset += sizeof(header);
    std::vector<char> payload(file.begin() + offset,
                              file.begin() + offset + header.payloadSize);
    offset += header.payloadSize;
    validSize = offset;

    std::size_t payloadOffset = 0;
    std::uint64_t sequence = 0;
    if (!Get(payload, payloadOffset, sequence)) {
      continue;
    }
    nextSequence = std::max(nextSequence, sequence + 1);
    if (header.type == kRecordAdd) {
      BreakpointRecord record;
      record.sequence = sequence;
      std::uint32_t metricTime = 0;
      std::int32_t state = 0;
      std::string fullId;
      std::string value;
      std::string valueType;
      std::string indexId;
      if (!Get(payload, payloadOffset, record.created) ||
          !Get(payload, payloadOffset, record.requiredMask) ||
          !Get(payload, payloadOffset, record.ackedMask) ||
          !Get(payload, payloadOffset, metricTime) ||
          !Get(payload, payloadOffset, state) ||
          !GetString(payload, payloadOffset, fullId) ||
          !GetString(payload, payloadOffset, value) ||
          !GetString(payload, payloadOffset, valueType) ||
          !GetString(payload, payloadOffset, indexId)) {
        continue;
      }
      record.metric = Metric::Restore(fullId, value, valueType, state,
                                      metricTime, indexId, sequence);
      breakpointRecords[sequence] = record;
    } else if (header.type == kRecordAck) {
      std::uint8_t ackedMask = 0;
      if (Get(payload, payloadOffset, ackedMask)) {
        auto item = breakpointRecords.find(sequence);
        if (item != breakpointRecords.end()) {
          item->second.ackedMask = ackedMask;
        }
      }
    } else if (header.type == kRecordDelete) {
      breakpointRecords.erase(sequence);
    }
  }

  if (validSize < readSize) {
    int truncateFd = open(kSpoolPath, O_WRONLY);
    if (truncateFd >= 0) {
      ftruncate(truncateFd, static_cast<off_t>(validSize));
      fsync(truncateFd);
      close(truncateFd);
    }
  }

  for (auto item = breakpointRecords.begin();
       item != breakpointRecords.end();) {
    if ((item->second.ackedMask & item->second.requiredMask) ==
        item->second.requiredMask) {
      item = breakpointRecords.erase(item);
    } else {
      ++item;
    }
  }
}

void MetricManager::ExpireBreakpoint(std::uint64_t now) {
  const std::uint64_t retention =
      static_cast<std::uint64_t>(std::max(1, continueTimeHours)) * 3600;
  bool changed = false;
  for (auto item = breakpointRecords.begin();
       item != breakpointRecords.end();) {
    if (item->second.created + retention <= now) {
      SPDLOG_WARN("mqtt breakpoint expired sequence:{} metric:{}",
                  item->first, item->second.metric->ID());
      item = breakpointRecords.erase(item);
      changed = true;
    } else {
      ++item;
    }
  }
  if (changed) {
    CompactBreakpoint(false);
  }
}

void MetricManager::CompactBreakpoint(bool enforceLimit) {
  struct stat info {};
  if (enforceLimit &&
      (stat(kSpoolPath, &info) != 0 ||
       static_cast<std::size_t>(info.st_size) <= kSpoolHardLimit)) {
    return;
  }

  if (enforceLimit) {
    std::size_t estimated = 0;
    for (const auto& item : breakpointRecords) {
      estimated += sizeof(SpoolHeader) + SerializeAdd(item.second).size();
    }
    while (estimated > kSpoolCompactTarget && !breakpointRecords.empty()) {
      auto oldest = breakpointRecords.begin();
      std::size_t size =
          sizeof(SpoolHeader) + SerializeAdd(oldest->second).size();
      SPDLOG_ERROR("mqtt breakpoint cache full, evict sequence:{} metric:{}",
                   oldest->first, oldest->second.metric->ID());
      breakpointRecords.erase(oldest);
      estimated = estimated > size ? estimated - size : 0;
    }
  }

  std::string tempPath = std::string(kSpoolPath) + ".tmp";
  int fd = open(tempPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0660);
  if (fd < 0) {
    return;
  }
  bool success = true;
  for (const auto& item : breakpointRecords) {
    auto payload = SerializeAdd(item.second);
    SpoolHeader header{kSpoolMagic, kRecordAdd, {0, 0, 0},
                       static_cast<std::uint32_t>(payload.size())};
    if (!WriteAll(fd, reinterpret_cast<const char*>(&header),
                  sizeof(header)) ||
        !WriteAll(fd, payload.data(), payload.size())) {
      success = false;
      break;
    }
  }
  success = success && fsync(fd) == 0;
  close(fd);
  if (success) {
    rename(tempPath.c_str(), kSpoolPath);
  } else {
    unlink(tempPath.c_str());
  }
}

int MetricManager::SetMetric(const std::string& tid,
                             const std::string& args) {
  if (mpTelemetry.count(tid) > 0) {
    return mpTelemetry[tid]->Write(args);
  }
  return -99;
}

}  // namespace biz
}  // namespace xassets
