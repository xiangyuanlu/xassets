
#include "XAssets/Biz/Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
#include <iostream>

#include "XAssets/Biz/Monitor/MetricManager.h"
#include <unordered_map>
using json = nlohmann::json;
namespace xassets {
namespace biz {

Telemetry::Telemetry(std::string pid, std::string did, std::string name, std::function<std::shared_ptr<Metric>()> getter)
    : pid(pid), tid(did), name(name), getter(getter) {
  attrMod = 0;
  isDel = 0;
}

Telemetry::Telemetry(std::string pid, std::string tid, std::string id,
                     std::string name, std::string vType, std::string unit,
                     std::function<std::shared_ptr<Metric>()> getter)
    : pid(pid),
      tid(tid),
      id(id),
      name(name),
      vType(vType),
      unit(unit),
      getter(getter) {
  attrMod = 1;
  isDel = 0;
}
Telemetry::Telemetry(std::string pid, std::string tid, std::string id,
                     std::string name, std::string vType, std::string unit,
                     std::function<std::shared_ptr<Metric>()> getter,
                     std::function<int(std::string)> setter)
    : pid(pid),
      tid(tid),
      id(id),
      name(name),
      vType(vType),
      unit(unit),
      getter(getter),
      setter(setter) {
  attrMod = 2;
  isDel = 0;
}

string Telemetry::ID() { return tid; }
string Telemetry::PID() { return pid; }
string Telemetry::IDV3r5() {return idv3r5;}
string Telemetry::StdID() {return id;}
string Telemetry::Name() {return name;}

string Telemetry::Attribute(std::string idn) {
  if(!idn.empty()){
    idv3r5 = pid + "_" + idn;
  }
  if(pid == "project_root"){
    idv3r5 = tid;
  }
  if (attrMod == 0) {
    json js;
    js["name"] = name;
    js["ci_type"] = "2";
    if (brdType_.empty() == false) {
      js["device_type"] = brdType_;
    }
    js["event_rules"] = json::array();
    return js.dump();
  } else if (attrMod == 1) {
    json js;
    js["name"] = name;
    js["ci_type"] = "3";
    js["spot_type"] = id.substr(0, 1);  // 1
    js["access"] = "r";
    js["data_source"] = "0";
    js["event_rules"] = json::array();
    js["id"] = id;
    js["map_ids"] = id;
    if(!idn.empty()){
      js["id"] = idn;
      js["map_ids"] = idn;
    }
    js["precision"] = "";
    if (vType == "float") {
      js["precision"] = "2";
    }

    js["unit"] = unit;
    js["value_type"] = vType;

    return js.dump();
  } else if (attrMod == 2) {
    json js;
    js["name"] = name;
    js["ci_type"] = "3";
    js["spot_type"] = "3";
    if (getter == nullptr) {
      js["access"] = "w";
    } else {
      js["access"] = "rw";
    }

    js["data_source"] = "0";
    js["event_rules"] = json::array();
    js["id"] = id;
    js["map_ids"] = id;
    if(!idn.empty()){
      js["id"] = idn;
      js["map_ids"] = idn;
    }
    js["precision"] = "";
    if (vType == "float") {
      js["precision"] = "2";
    }

    js["unit"] = unit;
    js["value_type"] = vType;

    return js.dump();
  }
  return "{}";
}
int Telemetry::Invalidate() {
  if (getter == nullptr) return 0;
  auto m = getter();

  if (m != nullptr) {
//    m->id = tid;
    m->id = tid + ";" + name;   //jianhang iot need metric name
    m->IndexId = idv3r5;
    m->valType = vType;
    MetricManager::GetInstance().AddMetric(m);
  }
  return 0;
}

int Telemetry::Write(std::string args) {
  if (setter != nullptr) {
    return setter(args);
  }
  return -1;
}
void Telemetry::SetName(string tName) { name = tName; }

void Telemetry::SetDel() { isDel = 1; }
int Telemetry:: IsDel() { return isDel; }

void Telemetry::SetBordType(const std::string type) { brdType_ = type; }
}  // namespace biz
}  // namespace xassets