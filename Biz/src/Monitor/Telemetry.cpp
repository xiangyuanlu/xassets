
#include "XAssets/Biz/Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
#include <iostream>

#include "XAssets/Biz/Monitor/MetricManager.h"
using json = nlohmann::json;
namespace xassets {
namespace biz {

Telemetry::Telemetry(std::string pid, std::string did, std::string name)
    : pid(pid), tid(did) {
  json js;
  js["name"] = name;
  js["ci_type"] = "2";
  js["event_rules"] = json::array();
  jsAttribute = js.dump();
}

Telemetry::Telemetry(std::string pid, std::string tid, std::string id,
                     std::string name, std::string vType, std::string unit,
                     std::function<std::shared_ptr<Metric>()> getter)
    : pid(pid), tid(tid), id(id), name(name), getter(getter) {
  json js;
  js["name"] = name;
  js["ci_type"] = "3";
  js["spot_type"] = id.substr(0,1);  // 1
  js["access"] = "r";
  js["data_source"] = "0";
  js["event_rules"] = json::array();
  js["id"] = id;
  js["precision"] = "";
  if (vType == "float") {
    js["precision"] = "2";
  }

  js["unit"] = unit;
  js["value_type"] = vType;
  //  "access": "rw",
  //         "aggregator": "0",
  //         "ci_type": "3",
  //         "codec": "S0062",
  //         "codecex": "",
  //         "compressor": "",
  //         "data_source": "0",
  //         "default": "",
  //         "event_rules": [],
  //         "filter": "",
  //         "group": "1",
  //         "id": "1_3_0",
  //         "mapper": "",
  //         "name": "模拟量采集点演示3",
  //         "precision": "1",
  //         "privilege": "1",
  //         "professional_type": "",
  //         "resource_id": "1_0_214_1_3_0",
  //         "spot_type": "1",
  //         "unit": "",
  //         "value_type": "float"
  jsAttribute = js.dump();
}
Telemetry::Telemetry(std::string pid, std::string tid, std::string id,
                     std::string name, std::string vType, std::string unit,
                     std::function<std::shared_ptr<Metric>()> getter,
                     std::function<int(std::string)> setter)
    : pid(pid), tid(tid), id(id), name(name), getter(getter), setter(setter) {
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
  js["precision"] = "";
  if (vType == "float") {
    js["precision"] = "2";
  }

  js["unit"] = unit;
  js["value_type"] = vType;

  jsAttribute = js.dump();
}

string Telemetry::ID() { return tid; }
string Telemetry::PID() { return pid; }
string Telemetry::Attribute() { return jsAttribute; }
int Telemetry::Invalidate() {
  if (getter == nullptr) return 0;
  auto m = getter();

  if (m != nullptr) {
    m->id = tid;
    MetricManager::GetInstance().AddMetric(m);
  }
}

int Telemetry::Write(std::string args) {
  if (setter != nullptr) {
    return setter(args);
  }
  return -1;
}
}  // namespace biz
}  // namespace xassets