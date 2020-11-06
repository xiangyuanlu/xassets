

#pragma once

#include <XAssets/Biz/Monitor/MetricQueue.h>

#include <memory>
#include <mutex>
namespace xassets {
namespace biz {

class MetricManager {
  friend class Telemetry;

 private:
  MetricManager();
  ~MetricManager();
  MetricManager(const MetricManager&) = delete;
  MetricManager& operator=(const MetricManager&) = delete;

 private:
  std::mutex mtxMq;
  weak_ptr<MetricQueue> mqArray[16];

  int AddMetric(shared_ptr<Metric> m);

 public:
  static MetricManager& GetInstance();

  shared_ptr<MetricQueue> AddMetricQueue();
};
}  // namespace biz
}  // namespace xassets