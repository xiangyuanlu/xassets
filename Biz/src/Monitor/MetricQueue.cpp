#include <XAssets/Biz/Monitor/MetricQueue.h>

#include <iostream>
#include <thread>
namespace xassets {
namespace biz {

int MetricQueue::AddMetric(shared_ptr<Metric> m) {
  std::cout << "add" << std::endl;
  std::unique_lock<mutex> lk(mtxMetrics);
  // if (qMetrics.size() > 16) {
  //   qMetrics.pop();
  // }
  qMetrics.push(m);
  cvMetrics.notify_all();
  return 0;
}
vector<shared_ptr<Metric>> MetricQueue::GetMetrics() {
  // std::cout << "gm" << std::endl;

  // std::unique_lock<mutex> lk(mtxMetrics);
  // cvMetrics.wait_for(lk, 500ms, [this] { return qMetrics.empty() != false;
  // });
  std::cout << "grrr" << std::endl;
  // while (qMetrics.empty() != false) {
  //   metrics.push_back(qMetrics.front());
  //   qMetrics.pop();
  // }

  vector<shared_ptr<Metric>> vec;
  std::cout << "grrr11" << std::endl;
  return vec;
}
}  // namespace biz
}  // namespace xassets