

#pragma once
#include <functional>
#include <memory>
#include <string>

#include "XAssets/Biz/Monitor/Metric.h"
namespace xassets {
namespace biz {

class Telemetry {
 public:
  Telemetry(std::string pid, std::string did, std::string name, std::function<std::shared_ptr<Metric>()> getter);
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
  string Attribute(std::string idv3r5 = "");
  int IsDel();

  int Write(std::string args);
  void SetName(string tName);
  void SetDel();
  void SetBordType(const std::string type);
  string IDV3r5();
  string StdID();
  string Name();

 private:
  std::string tid;
  std::string id;
  std::string name;
  std::string pid;
  std::string brdType_ = "";
  int attrMod;
  std::string vType;
  std::string unit;
  std::function<std::shared_ptr<Metric>()> getter;
  std::function<int(std::string)> setter;
  int isDel;
  std::string idv3r5 = "";
};

}  // namespace biz
}  // namespace xassets