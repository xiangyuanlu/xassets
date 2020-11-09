#include <XAssets/Biz/Monitor/MetricQueue.h>

#include <iostream>
#include <thread>
namespace xassets {
namespace biz {

int MetricQueue::AddMetric(shared_ptr<Metric> m) {
    std::unique_lock<mutex> lk(mtxMetrics);
  if (lstMetrics.size() > 32) {
    lstMetrics.pop_front();
  }
  lstMetrics.push_back(m);

  cvMetrics.notify_all();
  return 0;
}
vector<shared_ptr<Metric>> MetricQueue::GetMetrics() {
  std::unique_lock<mutex> lk(mtxMetrics);
  cvMetrics.wait_for(lk, 5s, [this] { return lstMetrics.empty() == false; });

  std::vector<shared_ptr<Metric>> metrics;

  while (lstMetrics.empty() == false) {
    metrics.push_back(lstMetrics.front());
    lstMetrics.pop_front();
  }

  return metrics;
}
}  // namespace biz
}  // namespace xassets