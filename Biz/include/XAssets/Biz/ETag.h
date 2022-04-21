
#pragma once
#include <cinatra/nlohmann_json.hpp>
#include <ctime>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#include "XAssets/Biz/Monitor/Telemetry.h"
using namespace std;

using json = nlohmann::json;
namespace xassets {

namespace biz {

class ETag {
 public:
  ETag(string esn, string pid, int index);
  ETag();

 public:
  json ToJson();
  json ToTXJson();
  json ToGjJson();
  void Update(std::string esnTxt);
  void Update();
  void Update(uint16_t ledSts);
  void Update(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
              uint16_t status);
  void UpdateCabInfo(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
                     uint16_t state);
  string ID();

  bool IsDummy();
  int Invalidate(int mod);

  void SetVersion(string version);

 private:
  static const string UStatus[];
  time_t updateTime = 0;
  int index;
  string stripESN;
  string parentID;
  string cid;  // cmdb id
  string tID = "";  // tag id
  bool allFF = true;
  string tInfo = "";  // tag info
  int tagLen = 0;    // tag len

  time_t timeInvalid = 0;
  int ValuePushMax = 5 * 60;

  int prevTime[16] = {0};
  char paramChg[16] = {0};
  string cabID;
  int cabU;
  int cabState;
  int hasEic = 0;
  int uNum = 0;
  int uStat = 0;
  uint16_t ledSts = 0;
  map<string, shared_ptr<Telemetry>> mpTelemetry;

  bool version48 = true;  // version is 4.8 ?
  bool dummy = false;

 private:
//  void AddTelemetry();
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter,
                    function<int(string)> setter);
};
}  // namespace biz
}  // namespace xassets