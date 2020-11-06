#include <XAssets/Biz/Monitor/MetricQueue.h>
namespace xassets {
namespace biz {

int MetricQueue::AddMetric(shared_ptr<Metric> m) {
  vector<shared_ptr<Metric>> metrics;

  std::unique_lock<mutex> lk(mtxMetrics);
  if (qMetrics.size() > 16) {
    qMetrics.pop();
  }
  qMetrics.push(m);
  cvMetrics.notify_all();
  return 0;
}
vector<shared_ptr<Metric>> MetricQueue::GetMetrics() {
  vector<shared_ptr<Metric>> metrics;

  std::unique_lock<mutex> lk(mtxMetrics);
  cvMetrics.wait_for(lk, 1s, [this] { return qMetrics.empty() != false; });

  while (qMetrics.empty() != false) {
    metrics.push_back(qMetrics.front());
    qMetrics.pop();
  }
  return metrics;
}
}  // namespace biz
}  // namespace xassets