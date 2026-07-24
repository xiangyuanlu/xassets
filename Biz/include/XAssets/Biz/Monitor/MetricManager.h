

#pragma once

#include <XAssets/Biz/Monitor/MetricQueue.h>
#include <XAssets/Biz/Monitor/Telemetry.h>

#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace xassets {
namespace biz {

class MetricManager {
  friend class Telemetry;
  friend class AssetStrip;
  friend class ETag;
  friend class XDUDManager;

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
  int AddMetric(shared_ptr<Metric> m);
  int AddTelemetry(shared_ptr<Telemetry> m);
  int DelTelemetry(shared_ptr<Telemetry> m);

public:
  static MetricManager &GetInstance();

  std::vector<shared_ptr<Telemetry>> GetAllTelemetry();
  std::vector<std::shared_ptr<Metric>> GetAllMetric();
  void PushAllMetric();
  void PushAllMetric(const shared_ptr<MetricQueue>& targetQueue);
  shared_ptr<MetricQueue> AddMetricQueue();

  int SetMetric(const std::string &tid, const std::string &args);
};
} // namespace biz
} // namespace xassets
