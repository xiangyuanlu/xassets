#pragma once

#include <XAssets/Biz/Monitor/Metric.h>

#include <condition_variable>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using namespace std;
namespace xassets {
namespace biz {

class MetricQueue {
 private:
  mutex mtxMetrics;
  condition_variable cvMetrics;
  list<shared_ptr<Metric>> lstMetrics;

 private:
 public:
  int AddMetric(shared_ptr<Metric> m);
  vector<shared_ptr<Metric>> GetMetrics();
};
}  // namespace biz
}  // namespace xassets