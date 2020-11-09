

#pragma once
#include <functional>
#include <memory>
#include <string>

#include "XAssets/Biz/Monitor/Metric.h"
namespace xassets {
namespace biz {

class Telemetry {
 public:
  Telemetry(std::string pid, std::string did, std::string name);
  Telemetry(std::string pid, std::string tid, std::string id, std::string name,
            std::string mType, std::string unit,
            std::function<std::shared_ptr<Metric>()> getter);
  int Invalidate();
  string ID();
  string PID();
  string Attribute();

 private:
  std::string tid;
  std::string id;
  std::string name;
  std::string pid;
  std::string jsAttribute;
  std::function<std::shared_ptr<Metric>()> getter;
};

}  // namespace biz
}  // namespace xassets