
#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <ctime>
#include "XAssets/Biz/Monitor/Telemetry.h"

using namespace std;

using json = nlohmann::json;
namespace xassets {

namespace biz {

class ETag {
 public:
  ETag(int index);
  ETag(int idx, const string& cId);

 public:
  json ToJson();
  void Update(uint16_t ledSts);
  void Update(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
              uint16_t status);

  string ID();

 private:
  static const string UStatus[];
  time_t updateTime = 0;
  int index;
  string cid; // id in cmdb
  string tID;
  int hasEic = 0;
  int uNum = 0;
  int uStat = 0;
  uint16_t ledSts=0;

  vector<shared_ptr<Telemetry>> mpTelemetry;
  //map<string, shared_ptr<Telemetry>> mpTelemetry;

private:
  string EnvTxt(int val);

  void AddTelemetry(string parentId);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);
};
}  // namespace biz
}  // namespace xassets