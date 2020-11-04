

#pragma once

namespace xassets {
namespace biz {

class MetricManager {
 private:
  MetricManager();
  ~MetricManager();
  MetricManager(const MetricManager&) = delete;
  MetricManager& operator=(const MetricManager&) = delete;

 public:
  static MetricManager& GetInstance();
};
}  // namespace biz
}  // namespace xassets