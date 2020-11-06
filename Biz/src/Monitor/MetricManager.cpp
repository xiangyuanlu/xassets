#include <XAssets/Biz/Monitor/MetricManager.h>

namespace xassets {

namespace biz {

MetricManager::MetricManager() {}
MetricManager::~MetricManager() {}
MetricManager& MetricManager::GetInstance() {
  static MetricManager mm;
  return mm;
}

int MetricManager::AddMetric(shared_ptr<Metric> m) {
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray[i].lock()) {
      q->AddMetric(m);
    }
  }
  return 0;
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
}  // namespace biz

}  // namespace xassets