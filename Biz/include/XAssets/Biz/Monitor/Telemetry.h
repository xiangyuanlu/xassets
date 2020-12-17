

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
  Telemetry(std::string pid, std::string tid, std::string id, std::string name,
            std::string mType, std::string unit,
            std::function<std::shared_ptr<Metric>()> getter,
            std::function<int(std::string)> setter);
  int Invalidate();
  string ID();
  string PID();
  string Attribute();

  int Write(std::string args);
  void SetName(string tName);
 private:
  std::string tid;
  std::string id;
  std::string name;
  std::string pid;

  int attrMod;
  std::string vType;
  std::string unit;
  std::function<std::shared_ptr<Metric>()> getter;
  std::function<int(std::string)> setter;
};

}  // namespace biz
}  // namespace xassets