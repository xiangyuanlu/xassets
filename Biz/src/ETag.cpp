
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETag.h>
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <stdlib.h>
namespace xassets {
namespace biz {

const string ETag::UStatus[] = {
    "告警", "空闲", "占用", "预占", "定位", "下架", "上架", "维护",
};
ETag::ETag() { dummy = true; }
ETag::ETag(string esn, string pid, int idx)
    : stripESN(esn), parentID(pid), index(idx), tagLen(-1) {
  cid = pid + "_" + std::to_string(idx + 1);

  AddTelemetry(
      "1", "标签Id(" + std::to_string(index + 1) + ")", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[0] == 0 || paramChg[0]) {
          paramChg[0] = 0;
          prevTime[0] = timeInvalid;
          return make_shared<Metric>(tID);
        }
        return nullptr;
      });
  AddTelemetry(
      "2", "U位高度(" + std::to_string(index + 1) + ")", "int", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[1] == 0 || paramChg[1]) {
          paramChg[1] = 0;
          prevTime[1] = timeInvalid;
          return make_shared<Metric>(std::to_string(uNum));
        }
        return nullptr;
      });
  AddTelemetry(
      "3", "标签状态(" + std::to_string(index + 1) + ")", "int", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[2] == 0 || paramChg[2]) {
          paramChg[2] = 0;
          prevTime[2] = timeInvalid;
          return make_shared<Metric>(std::to_string(hasEic));
        }
        return nullptr;
      });

  AddTelemetry(
      "4", "U位灯状态(" + std::to_string(index + 1) + ")", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[3] == 0 || paramChg[3]) {
          paramChg[3] = 0;
          prevTime[3] = timeInvalid;
          json jsLed;
          jsLed["red"] = (ledSts >> 4) & 0x0f;
          jsLed["blue"] = (ledSts >> 0) & 0x0f;
          return make_shared<Metric>(jsLed.dump());
        }
        return nullptr;
      });

  AddTelemetry(
      "1", "标签信息(" + std::to_string(index + 1) + ")", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[4] == 0 || paramChg[4]) {
          paramChg[4] = 0;
          prevTime[4] = timeInvalid;
          return make_shared<Metric>(tInfo);
        }
        return nullptr;
      },
      [&](string args) -> int {
        auto &am = xassets::biz::AssetsManager::GetInstance();
        auto strip = am.GetStrip(stripESN);
        if (strip == nullptr) {
          return 1;
        }
        int rc = 0;
        try {
          if (!hasEic) {
            return 2;
          }
          string nextInfo = tInfo;
          if (args == "$READ") {
            nextInfo = "";
            rc = strip->ReadTagInfo(index + 1, nextInfo);
          } else {
            rc = strip->SetTagInfo(index + 1, args);
            if (rc == 0) {
              nextInfo = args;
            }
          }
          if (rc == 0 && tInfo != nextInfo) {
            tInfo = nextInfo;
            paramChg[4] = 1;
            Invalidate(0);
          }
        } catch (const exception &e) {
          rc = 3;
        }
        return rc;
      });
  AddTelemetry(
      "2", "机柜信息(" + std::to_string(index + 1) + ")", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[8] == 0 || paramChg[8]) {
          paramChg[8] = 0;
          prevTime[8] = timeInvalid;
          json js;
          js["id"] = cabID;
          js["u_len"] = cabU;
          js["status"] = cabState;
          return make_shared<Metric>(js.dump());
        }
        return nullptr;
      },
      [&](string args) -> int {
        auto &am = xassets::biz::AssetsManager::GetInstance();
        auto strip = am.GetStrip(stripESN);
        if (strip == nullptr) {
          return 1;
        }
        int rc = 0;
        try {
          json js = json::parse(args);
          if (js.is_null()) {
            return 2;
          }

          auto tid = js["id"].get<string>();
          auto u_len = js["u_len"].get<int>();
          auto sts = js["status"].get<int>();

          rc = strip->SetCabInfo(index, tid, u_len, sts);
          if (rc == 0 &&
              (cabID != tid || cabU != u_len || cabState != sts)) {
            cabID = tid;
            cabU = u_len;
            cabState = sts;

            paramChg[8] = 1;
            Invalidate(0);
          }
        } catch (const exception &e) {
          rc = 3;
        }

        return rc;
      });

  AddTelemetry(
      "3", "标签U高(" + std::to_string(index + 1) + ")", "int", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[9] == 0 || paramChg[9]) {
          paramChg[9] = 0;
          prevTime[9] = timeInvalid;
          if (tagLen <= 0) {
            return make_shared<Metric>("0");
          } else {
            return make_shared<Metric>(to_string(tagLen));
          }
        }

        return nullptr;
      },
      [&](string args) -> int {
        auto &am = xassets::biz::AssetsManager::GetInstance();
        auto strip = am.GetStrip(stripESN);
        if (strip == nullptr) {
          return 1;
        }
        if (!hasEic) {
          return 2;
        }
        int rc = strip->SetTagULen(index + 1, atoi(args.c_str()));
        if (rc != 0) {
          return rc;
        }
        int nextTagLen = atoi(args.c_str());
        if (tagLen != nextTagLen) {
          tagLen = nextTagLen;
          paramChg[9] = 1;
          Invalidate(0);
        }
        return rc;
      });
  AddTelemetry(
      "4", "标签序列号(" + std::to_string(index + 1) + ")", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (prevTime[10] == 0 || paramChg[10]) {
          paramChg[10] = 0;
          prevTime[10] = timeInvalid;
          return make_shared<Metric>(sn);
        }

        return nullptr;
      },
      [&](string args) -> int {
        auto &am = xassets::biz::AssetsManager::GetInstance();
        auto strip = am.GetStrip(stripESN);
        if (strip == nullptr) {
          return 1;
        }
        if (!hasEic) {
          return 2;
        }
        int rc = strip->SetTagUSn(index, args);
        if (rc != 0) {
          return rc;
        }
        if (sn != args) {
          sn = args;
          paramChg[10] = 1;
          Invalidate(0);
        }
        return rc;
      });
}

//void ETag::AddTelemetry() {
//  auto telem = std::make_shared<Telemetry>(parentID, cid,
//                                           "标签" + std::to_string(index + 1));
//
//  mpTelemetry[cid] = telem;
//
//  MetricManager::GetInstance().AddTelemetry(telem);
//}
void ETag::AddTelemetry(string id, string name, string vtype, string unit,
                        function<shared_ptr<Metric>()> getter) {
  auto idN = "2_" + std::to_string(100 + index + 1) + "_" + id;
  auto tid = parentID + "_" + idN;
  auto telem = std::make_shared<Telemetry>(parentID, tid, idN, name, vtype,
                                           unit, getter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void ETag::AddTelemetry(string id, string name, string vtype, string unit,
                        function<shared_ptr<Metric>()> getter,
                        function<int(string)> setter) {
  auto idN = "3_" + std::to_string(100 + index + 1) + "_" + id;
  auto tid = parentID + "_" + idN;
  auto telem = std::make_shared<Telemetry>(parentID, tid, idN, name, vtype,
                                           unit, getter, setter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

json ETag::ToJson() {
  json js;
  js["index"] = index + 1;
  js["has_eic"] = hasEic;
  js["id"] = tID;
  if (version48) {
    js["u_pos"] = uNum < 0 ? 1 : uNum;
    js["bus_status"] =
        uStat < (sizeof(UStatus) / sizeof(UStatus[0])) ? UStatus[uStat] : "--";
  } else {
    js["u_pos"] = "--";
    js["bus_status"] = "--";
  }

  js["red"] = (ledSts >> 4) & 0x0f;
  js["blue"] = (ledSts >> 0) & 0x0f;
  std::stringstream ss;
  ss << std::put_time(std::localtime(&updateTime), "%H:%M:%S");
  js["time"] = ss.str();
  return js;
}

json ETag::ToGjJson() {
  json js;
  js["index"] = index + 1;
  uint8_t red = (ledSts >> 4) & 0x0f;
  uint8_t blue = (ledSts >> 0) & 0x0f;
  int sts = 8;
  switch (ledSts) {
    case 0x01:
      sts = 0;
      break;
    case 0x10:
      sts = 1;
      break;
    case 0x02:
      sts = 2;
      break;
    case 0x20:
      sts = 3;
      break;
    case 0x11:
      sts = 4;
      break;
    case 0x22:
      sts = 5;
      break;
    case 0x12:
      sts = 6;
      break;
    case 0x21:
      sts = 7;
      break;
    default:
      break;
  }

  js["status"] = sts;
  js["tag"] = allFF ? "FFFFFFFFFFFFFFFF" : tID;

  return js;
}
json ETag::ToTXJson() {
  json js;
  js["index"] = index + 1;
  uint8_t red = (ledSts >> 4) & 0x0f;
  uint8_t blue = (ledSts >> 0) & 0x0f;
  int sts = 1;  // default= abnormal
  if (blue == 1) {
    sts = 0;
  } else if (red == 1) {
    sts = 1;
  } else if (blue == 2) {
    sts = 2;
  } else if (red == 2) {
    sts = 3;
  }
  js["status"] = sts;
  js["tag"] = allFF ? "0" : tID;

  return js;
}

int ETag::Invalidate(int mod) {
  if (mod == 0) {
    ValuePushMax = MetricManager::GetInstance().GetPushIntervalSeconds();
    timeInvalid = std::time(nullptr);
    for (auto tele : mpTelemetry) {
      tele.second->Invalidate();
    }
  } else {
    for (int i = 0; i < sizeof(prevTime) / sizeof(prevTime[0]); i++) {
      prevTime[i] = 0;
    }
  }
  return 0;
}

void ETag::Update(std::string esnTxt) {
  if (dummy) return;
  this->stripESN = esnTxt;
}
void ETag::Update() { Invalidate(0); }
void ETag::Update(uint16_t sts) {
  if (dummy) return;
  if (ledSts == sts) return;
  ledSts = sts;
  paramChg[3] = 1;
  Invalidate(0);
}
void ETag::Update(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
                  uint16_t status) {
  if (dummy) return;
  std::stringstream ss;
  ss << std::setfill('0') << std::hex << std::uppercase;
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((ida >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(ida & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idb >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idb & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idc >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idc & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idd >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idd & 0xff));

  const string nextID = ss.str();
  //just for abnormal test
  // switch ( index) {
  //   case 1:
  //       tID = "FFFFFFFFFFFFFFE1";
  //     break;
  //   case 2:
  //       tID = "FFFFFFFFFFFFFFEA";
  //     break;
  //   case 3:
  //       tID = "FFFFFFFFFFFFFFEB";
  //     break;
  //   case 4:
  //       tID = "FFFFFFFFFFFFFFEC";
  //     break;
  //   case 5:
  //       tID = "FFFFFFFFFFFFFFEE";
  //     break;
  //   case 6:
  //       tID = "FFFFFFFFFFFFFFFF";
  //     break;
  //   default:
  //     break;
  // }

  const int nextUStat = status & 0xff;
  const int nextUNum = (status >> 8) & 0xff;

  bool nextAllFF = false;
  if ((ida == 0xffff) && (idb == 0xffff) && (idc == 0xffff) &&
      (idd == 0xffff)) {
    nextAllFF = true;
  }

  int nextHasEic = 1;
  if (ida == 0xffff && idb == 0xffff && idc == 0xffff && idd == 0xffff) {
    nextHasEic = 0;
  }

  const bool idChanged = tID != nextID;
  const bool uNumChanged = uNum != nextUNum;
  const bool tagStatusChanged = hasEic != nextHasEic;

  tID = nextID;
  uStat = nextUStat;
  uNum = nextUNum;
  allFF = nextAllFF;
  hasEic = nextHasEic;
  updateTime = std::time(nullptr);
  paramChg[0] = idChanged ? 1 : paramChg[0];
  paramChg[1] = uNumChanged ? 1 : paramChg[1];
  paramChg[2] = tagStatusChanged ? 1 : paramChg[2];
  if (idChanged || uNumChanged || tagStatusChanged) {
    Invalidate(0);
  }
  timeAbnormalLatest = std::time(nullptr);
}

void ETag::UpdateCabInfo(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
                         uint16_t status) {
  if (dummy) return;
  std::stringstream ss;
  ss << std::setfill('0') << std::hex << std::uppercase;
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((ida >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(ida & 0xff));

  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idb >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idb & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idc >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idc & 0xff));

  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idd >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idd & 0xff));

  const string nextCabID = ss.str();
  const int nextCabState = status & 0xff;
  const int nextCabU = (status >> 8) & 0xff;
  const bool cabChanged =
      cabID != nextCabID || cabState != nextCabState || cabU != nextCabU;

  cabID = nextCabID;
  cabState = nextCabState;
  cabU = nextCabU;
  updateTime = std::time(nullptr);
  if (cabChanged) {
    paramChg[8] = 1;
    Invalidate(0);
  }
}

void ETag::UpdateSn(std::string snTxt) {
  if (dummy) return;
  if (sn == snTxt) return;
  this->sn = snTxt;
  paramChg[10] = 1;
  Invalidate(0);
}

string ETag::ID() { return tID; }
bool ETag::IsDummy() { return dummy; }
void ETag::SetVersion(string version) {
  if (version.find("4.6") == 0) {
    version48 = false;
  } else {
    version48 = true;
  }
}

AbnormalType ETag::GetAbnormalType(){
  if (tID.empty()){
    return AbnormalType::MaxType;
  }
  //16 FFFFFFFFFFFFFFFF  //占用 实际Ulen !=0 FFFF
  if (2 == uStat && 0 !=uNum && true == allFF){
    return AbnormalType::TagReadAbnormal;
  }

  string prefix = tID.substr(0, tID.length() -1);
  const char * suffix_p = tID.substr(tID.length() -1,1).c_str();
  char suffix = suffix_p[0];
  if (0 == prefix.compare("FFFFFFFFFFFFFFE")){
    if ('0' == suffix){
      return AbnormalType::TagIdShortCircuit;
    }else if ('0' < suffix && suffix < '9'){
      return AbnormalType::TagIdInComplete;
    }else if ('A' == suffix){
      return AbnormalType::TagIdCheckFailed;
    }else if ('B' == suffix){
      return AbnormalType::TagIdDataFormatFailed;
    }else if ('C' == suffix){
      return AbnormalType::TagIdULenCheckFailed;
    }else if ('E' == suffix){
      return AbnormalType::TagIdDisMatch;
    }
  }
  return AbnormalType::MaxType;
}


void ETag::Dispose() {
  for (auto tele : mpTelemetry) {
    MetricManager::GetInstance().DelTelemetry(tele.second);
  }
}

}  // namespace biz
}  // namespace xassets
