#include <XAssets/Biz/Monitor/MetricManager.h>

namespace xassets {

namespace biz {

MetricManager::MetricManager() {}
MetricManager::~MetricManager() {}
MetricManager& MetricManager::GetInstance() {
  static MetricManager mm;
  return mm;
}
}  // namespace biz

}  // namespace xassets