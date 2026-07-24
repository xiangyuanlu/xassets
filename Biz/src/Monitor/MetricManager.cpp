#include <XAssets/Biz/Monitor/MetricManager.h>
#include <mutex>

namespace xassets {

namespace biz {

MetricManager::MetricManager() {}
MetricManager::~MetricManager() {}
MetricManager &MetricManager::GetInstance() {
  static MetricManager mm;
  return mm;
}

void MetricManager::PushAllMetric() {
  std::vector<shared_ptr<Metric>> vec;
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    for (auto itm : metricsAll) {
      vec.push_back(itm.second);
    }
  }
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray[i].lock()) {
      q->ClearMetric();
      for (auto &m : vec) {
        q->AddMetric(m);
      }
    }
  }
}

void MetricManager::PushAllMetric(
    const shared_ptr<MetricQueue>& targetQueue) {
  if (targetQueue == nullptr) {
    return;
  }

  std::vector<shared_ptr<Metric>> vec;
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    for (auto itm : metricsAll) {
      vec.push_back(itm.second);
    }
  }

  targetQueue->ClearMetric();
  for (auto& metric : vec) {
    targetQueue->AddMetric(metric);
  }
}

int MetricManager::AddMetric(shared_ptr<Metric> m) {
  {
    std::unique_lock<std::mutex> lock(mtxMetricsAll);
    metricsAll[m->ID()] = m;
  }

  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray[i].lock()) {
      q->AddMetric(m);
    }
  }
  return 0;
}

int MetricManager::AddTelemetry(shared_ptr<Telemetry> t) {
  //  if (mpTelemetry.count(t->ID()) <= 0) {
  //    mpTelemetry[t->ID()] = t;
  //  }
  if (mpTelemetry.count(t->ID()) > 0) {
    return -1;
  }

  mpTelemetry[t->ID()] = t;
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray[i].lock()) {
      q->AddTelemetry(t);
    }
  }
  return 0;
}

int MetricManager::DelTelemetry(shared_ptr<Telemetry> t) {
  if (mpTelemetry.count(t->ID()) == 0) {
    return -1;
  }
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray[i].lock()) {
      q->DelTelemetry(t);
    }
  }
  if (mpTelemetry.count(t->ID()) > 0) {
    mpTelemetry.erase(t->ID());
  }
  return 0;
}

std::vector<shared_ptr<Telemetry>> MetricManager::GetAllTelemetry() {
  std::vector<shared_ptr<Telemetry>> vec;

  for (auto itm : mpTelemetry) {
    vec.push_back(itm.second);
  }
  return vec;
}

std::vector<std::shared_ptr<Metric>> MetricManager::GetAllMetric() {
  std::vector<shared_ptr<Metric>> vec;

  for (auto itm : metricsAll) {
    vec.push_back(itm.second);
  }
  return vec;
}
shared_ptr<MetricQueue> MetricManager::AddMetricQueue() {
  std::unique_lock<std::mutex> lk(mtxMq);
  for (int i = 0; i < 16; i++) {
    if (mqArray[i].lock() == nullptr) {
      auto mq = make_shared<MetricQueue>();
      mqArray[i] = mq;
      return mq;
    }
  }
  return nullptr;
}

int MetricManager::SetMetric(const std::string &tid, const std::string &args) {
  if (mpTelemetry.count(tid) > 0) {
    return mpTelemetry[tid]->Write(args);
  }
  return -99;
}
} // namespace biz

} // namespace xassets
