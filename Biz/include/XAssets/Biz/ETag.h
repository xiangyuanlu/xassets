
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

enum AbnormalType : uint8_t{
  AllType,
  UMissMatch,           //1 U位不匹配
  CommAbnormal,         //2 资产条通信异常
  TAbnormal,            //3 温度传感器异常
  HAbnormal,            //4 湿度传感器异常
  EICAbnormal,          //5 EIC异常
  TagIdDisMatch,        //6 标签不匹配
  TagReadAbnormal,      //7 标签无法识别占位,但FFFF
  TagIdShortCircuit,    //8 标签短路
  TagIdInComplete,      // 9 标签读取ID不完整
  TagIdCheckFailed,     //10 标签ID校验不通过
  TagIdDataFormatFailed,
  TagIdULenCheckFailed,
  StripCommBreak,       //通信中断
  MaxType,
};

enum AbnormalDevType : uint8_t {
  AllDev,
  Strip,
  Tag,
  MaxDev,
};

const int TAG_ERR_COUNT = 14;
const std::string TAG_ABNORMAL_MSG[TAG_ERR_COUNT] = {
 "占位","U位不匹配","资产条通信异常","温度异常","湿度异常","EIC异常",
 "标签不匹配","标签无法识别","标签短路","标签读取ID不完整", "标签ID校验不通过","标签ID数据格式不正确", "标签U高校验不通过", "通信中断"};
const std::string TAG_ABNORMAL_CODE[TAG_ERR_COUNT] = {
  "-","-","-","7FF","7FF", "-",
  "FFFFFFFFFFFFFFEE", "FFFFFFFFFFFFFFFF", "FFFFFFFFFFFFFFE0","FFFFFFFFFFFFFFE1~E8",
 "FFFFFFFFFFFFFFEA", "FFFFFFFFFFFFFFEB", "FFFFFFFFFFFFFFEC","7FF"};

struct AbnormalDev{
  string esn;
  string name;
  AbnormalDevType dev;
  AbnormalType ab_type;
  uint8_t uindex;
  string err_code;
  time_t tm;
};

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
  void UpdateSn(std::string snTxt);

  string ID();

  bool IsDummy();
  int Invalidate(int mod);

  void SetVersion(string version);
  AbnormalType GetAbnormalType();
  int GetIndex(){return index;}
  time_t GetAbnormalTime(){return timeAbnormalLatest;}
  void Dispose();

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
  time_t timeAbnormalLatest = 0;
  string sn ="";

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