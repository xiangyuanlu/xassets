
#include "XAssets/Biz/Monitor/Telemetry.h"

namespace xassets {
namespace biz {

Telemetry::Telemetry(std::string id, std::string name,
                     std::function<std::shared_ptr<Metric>()> getter)
    : id(id), name(name), getter(getter) {}
}  // namespace biz
}  // namespace xassets