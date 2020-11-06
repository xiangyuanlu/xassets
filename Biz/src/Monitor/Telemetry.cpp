
#include "XAssets/Biz/Monitor/Telemetry.h"

#include <iostream>

#include "XAssets/Biz/Monitor/MetricManager.h"
namespace xassets {
namespace biz {

Telemetry::Telemetry(std::string id, std::string name,
                     std::function<std::shared_ptr<Metric>()> getter)
    : id(id), name(name), getter(getter) {}

int Telemetry::Invalidate() {
  std::cout << "tele invalidate" << std::endl;
  auto m = getter();

  if (m != nullptr) {
    std::cout << "mmm" << std::endl;
    // MetricManager::GetInstance().AddMetric(m);
  }
}
}  // namespace biz
}  // namespace xassets