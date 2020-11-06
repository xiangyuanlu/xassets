

#pragma once
#include <functional>
#include <memory>
#include <string>

#include "XAssets/Biz/Monitor/Metric.h"
namespace xassets {
namespace biz {

class Telemetry {
 public:
  Telemetry(std::string id, std::string name,
            std::function<std::shared_ptr<Metric>()> getter);
  int Invalidate();

 private:
  std::string id;
  std::string name;

  std::function<std::shared_ptr<Metric>()> getter;
};

}  // namespace biz
}  // namespace xassets