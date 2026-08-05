

#pragma once

#include <XAssets/Biz/Monitor/MetricQueue.h>
#include <XAssets/Biz/Monitor/Telemetry.h>

#include <map>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace xassets {
namespace biz {

class MetricManager {
  friend class Telemetry;
  friend class AssetStrip;
  friend class ETag;
  friend class XDUDManager;

 public:
  struct BreakpointRecord {
    std::uint64_t sequence = 0;
    std::uint64_t created = 0;
    std::uint8_t requiredMask = 0;
    std::uint8_t ackedMask = 0;
    shared_ptr<Metric> metric;
  };

 private:
  MetricManager();
  ~MetricManager();
  MetricManager(const MetricManager &) = delete;
  MetricManager &operator=(const MetricManager &) = delete;

private:
  std::mutex mtxMq;
  weak_ptr<MetricQueue> mqArray[16];

  std::mutex mtxMetricsAll;
  std::unordered_map<std::string, shared_ptr<Metric>> metricsAll;

  std::map<string, shared_ptr<Telemetry>> mpTelemetry;
  std::mutex mtxBreakpoint;
  std::map<std::uint64_t, BreakpointRecord> breakpointRecords;
  std::uint64_t nextSequence = 1;
  std::atomic<bool> running{true};
  std::thread schedulerThread;
  int breakPoint = 0;
  int continueTimeHours = 24;
  std::atomic<bool> pushUnchangedEnabled{true};
  std::atomic<int> pushIntervalSeconds{15 * 60};
  std::uint8_t northMask = 0;

  int AddMetric(shared_ptr<Metric> m);
  int AddTelemetry(shared_ptr<Telemetry> m);
  int DelTelemetry(shared_ptr<Telemetry> m);
  void DispatchMetric(const shared_ptr<Metric>& metric);
  void Scheduler();
  std::uint64_t AllocateDeliveryId();
  bool AppendAdd(const BreakpointRecord& record);
  bool AppendAck(std::uint64_t sequence, std::uint8_t ackedMask);
  bool AppendDelete(std::uint64_t sequence);
  bool AppendAckBatch(
      const std::vector<std::pair<std::uint64_t, std::uint8_t>>& acknowledgments,
      const std::vector<std::uint64_t>& completed);
  void LoadBreakpoint();
  void CompactBreakpoint(bool enforceLimit);
  void ExpireBreakpoint(std::uint64_t now);

public:
  static MetricManager &GetInstance();

  std::vector<shared_ptr<Telemetry>> GetAllTelemetry();
  std::vector<std::shared_ptr<Metric>> GetAllMetric();
  void PushAllMetric();
  void PushAllMetric(const shared_ptr<MetricQueue>& targetQueue);
  shared_ptr<MetricQueue> AddMetricQueue();
  void ConfigureMqttPolicy(int breakPoint, int continueTimeHours,
                           int pushUnchanged, int pushIntervalMinutes,
                           std::uint8_t northMask);
  int GetPushIntervalSeconds() const;
  void PersistMetricsForNorth(
      std::uint8_t northBit,
      const std::vector<std::shared_ptr<Metric>>& metrics);
  std::vector<std::shared_ptr<Metric>> GetPendingMetrics(
      std::uint8_t northBit, std::size_t maxCount);
  void AckMetrics(std::uint8_t northBit,
                  const std::vector<std::uint64_t>& deliveryIds);

  int SetMetric(const std::string &tid, const std::string &args);
};
} // namespace biz
} // namespace xassets
