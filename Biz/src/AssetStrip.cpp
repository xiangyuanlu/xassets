
#include <XAssets/Biz/AssetStrip.h>
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETagLedManager.h>
#include <XAssets/Biz/FirmwareManager.h>
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigStrip.h>
#include <XAssets/Util/Base64.h>
#include <spdlog/spdlog.h>
#include <XAssets/Util/UtilString.h>

#include <array>
#include <chrono>
#include <iomanip>
#include <strstream>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::config;

namespace xassets {
namespace biz {


AssetStrip::AssetStrip(int idx, int addr, int trycnt, string esnTxt,
                       string name, string ver,
                       string insModTxt,  // instal mode
                       shared_ptr<transfer::Channel> channel)
    : index(idx),
      addr(addr),
      tryCnt(trycnt),
      esn(esnTxt),
      name(name),
      version(ver),
      versionWant(ver),
      insModExpt(insModTxt),
      channel(channel),
      ledSetFlag(false),
      stripReadDataFinish_(false) {
  if (addr < -255) {
    this->rid = esnTxt;
    return;
  }

  this->ValuePushMax =
      MetricManager::GetInstance().GetPushIntervalSeconds();
  this->TempeDiffMax = ConfigGlobal::GetInstance().GetThresTempe();
  this->HumiDiffMax = ConfigGlobal::GetInstance().GetThresHumi();
  if (index <= 0) {  // add to config
    index =
        ConfigStrip::GetInstance().AddStrip(addr, name, version, channel->ID());
  }

  timeUpdate = std::time(nullptr);
  auto zc = dynamic_pointer_cast<ZigbeeChannel>(channel);
  if (zc != nullptr) {
    stripChannelType = 2;
  }
  auto pInfo = channel->PortInfo();
  auto comName = std::get<0>(pInfo);
  masterPort = std::stoi(comName.substr(3)) - 1;
  if (masterPort < 0) masterPort = 0;
  std::stringstream stream;
  stream << "0_" << comName.substr(3) << std::setfill('0') << std::setw(2)
         << addr;
  cid = stream.str();
  AddTelemetry("project_root", [&]() -> shared_ptr<Metric> {
    int nValue = 1;
    if (!GetStatusComm()) {
      nValue = 0;
    } else if (collection != 0) {
      nValue = 30;
    }

    if (std::abs(timeInvalid - prevTime[21]) > ValuePushMax ||
        (nValue != prevValue[21])) {
      if (prevTime[21] == 0) {
        prevTime[21] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[21] = timeInvalid;
      }
      prevValue[21] = nValue;

      return make_shared<Metric>(nValue);
    }
    return nullptr;
  });

  AddTelemetry("1_1_0", "内置温度(上)", "float", "°C",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(0); });

  AddTelemetry("1_2_0", "内置温度(中)", "float", "°C",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(1); });
  AddTelemetry("1_3_0", "内置温度(下)", "float", "°C",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(2); });
  // AddTelemetry("1_4_0", "外置温度(上)", "float", "°C",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(3); });
  // AddTelemetry("1_5_0", "外置温度(中)", "float", "°C",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(4); });
  // AddTelemetry("1_6_0", "外置温度(下)", "float", "°C",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(5); });
  AddTelemetry("1_7_0", "内置湿度(上)", "float", "%RH",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(6); });
  AddTelemetry("1_8_0", "内置湿度(中)", "float", "%RH",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(7); });
  AddTelemetry("1_9_0", "内置湿度(下)", "float", "%RH",
               [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(8); });
  // AddTelemetry("1_10_0", "外置湿度(上)", "float", "%RH",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(9); });
  // AddTelemetry("1_11_0", "外置湿度(中)", "float", "%RH",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(10); });
  // AddTelemetry("1_12_0", "外置湿度(下)", "float", "%RH",
  //              [&]() -> shared_ptr<Metric> { return this->GetEnvMetric(11); });

  AddTelemetry("1_13_0", "U位长度", "int", "U", [&]() -> shared_ptr<Metric> {
    int nValue = 0;

    if (!GetStatusComm()) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x801e;  // stop sample
    } else {
      nValue = UNum;
    }

    if (std::abs(timeInvalid - prevTime[12]) > ValuePushMax ||
        (nValue != prevValue[12])) {
      if (prevTime[12] == 0) {
        prevTime[12] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[12] = timeInvalid;
      }
      prevValue[12] = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry("1_101_0", "软件版本号", "string", "",
               [&]() -> shared_ptr<Metric> {
                 std::string nValue = "";

                 if (!GetStatusComm()) {
                   nValue = "T";
                 } else if (collection != 0) {
                   nValue = "S";  // stop sample
                 } else {
                   nValue = version;
                 }

                 if (std::abs(timeInvalid - prevTime[13]) > ValuePushMax ||
                     (nValue != prevTxtValue[13])) {
                   if (prevTime[13] == 0) {
                     prevTime[13] = timeInvalid + rand() % ValuePushMax;
                   } else {
                     prevTime[13] = timeInvalid;
                   }

                   prevTxtValue[13] = nValue;

                   if (nValue == "T") {
                     return make_shared<Metric>(0);
                   } else if (nValue == "S") {
                     return make_shared<Metric>(30);
                   } else {
                     if (nValue.empty()) {
                       return nullptr;
                     }
                     return make_shared<Metric>("V" + nValue);
                   }
                 }
                 return nullptr;
               });

  AddTelemetry("2_2_0", "设备型号", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = 0;

    if (!GetStatusComm()) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x801e;  // stop sample
    } else {
      nValue = stripType;
    }

    if (std::abs(timeInvalid - prevTime[14]) > ValuePushMax ||
        (nValue != prevValue[14])) {
      if (prevTime[14] == 0) {
        prevTime[14] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[14] = timeInvalid;
      }
      prevValue[14] = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry("2_3_0", "地址码", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = 0;

    if (!GetStatusComm()) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x801e;  // stop sample
    } else {
      nValue = this->addr;
    }

    if (std::abs(timeInvalid - prevTime[15]) > ValuePushMax ||
        (nValue != prevValue[15])) {
      if (prevTime[15] == 0) {
        prevTime[15] = timeInvalid + rand() % ValuePushMax;
    } else {
        prevTime[15] = timeInvalid;
      }
      prevValue[15] = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry("2_4_0", "安装模式", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = 0;

    if (!GetStatusComm()) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x801e;  // stop sample
    } else {
      nValue = (insMod == "U") ? 0 : 1;
    }

    if (std::abs(timeInvalid - prevTime[16]) > ValuePushMax ||
        (nValue != prevValue[16])) {
      if (prevTime[16] == 0) {
        prevTime[16] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[16] = timeInvalid;
      }
      prevValue[16] = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(to_string(nValue));
        //        return make_shared<Metric>(nValue == 0 ? "上安装" : "下安装");
      }
    }
    return nullptr;
  });

  AddTelemetry("2_5_0", "ESN", "string", "", [&]() -> shared_ptr<Metric> {
    string nValue = "";

    if (!GetStatusComm()) {
      nValue = "+";
    } else if (collection != 0) {
      nValue = "-";  // stop sample
    } else {
      nValue = esn;
    }

    if (std::abs(timeInvalid - prevTime[17]) > ValuePushMax ||
        (nValue != prevTxtValue[17])) {
      if (prevTime[17] == 0) {
        prevTime[17] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[17] = timeInvalid;
      }
      prevTxtValue[17] = nValue;

      if (nValue == "+") {
        return make_shared<Metric>(0);
      } else if (nValue == "-") {
        return make_shared<Metric>(30);
      } else {
        if (nValue.empty()) {
          return nullptr;
        }
        return make_shared<Metric>(nValue);
      }
    }
    return nullptr;
  });

  AddTelemetry("2_10_0", "通讯状态", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = 0;

    if (!GetStatusComm()) {
      nValue = 2;
    } else if (collection != 0) {
      nValue = 1;  // stop sample
    } else {
      nValue = 0;
    }

    if (std::abs(timeInvalid - prevTime[19]) > ValuePushMax ||
        (nValue != prevValue[19])) {
      if (prevTime[19] == 0) {
        prevTime[19] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[19] = timeInvalid;
      }
      prevValue[19] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });
  AddTelemetry(
      "3_202_0", "机柜信息表", "string", "",
      [&]() -> shared_ptr<Metric> {
        if (std::abs(timeInvalid - prevTime[20]) > ValuePushMax) {
          if (prevTime[20] == 0) {
            prevTime[20] = timeInvalid + rand() % ValuePushMax;
          } else {
            prevTime[20] = timeInvalid;
          }

          if (!GetStatusComm()) {
            return make_shared<Metric>(0);
          } else if (collection != 0) {
            return make_shared<Metric>(30);
          } else {
            return make_shared<Metric>("");
          }
        }
        return nullptr;
      },
      [&](string args) -> int {
        int rc = 0;
        try {
          json js = json::parse(args);
          if (js.is_null()) {
            return 1;
          }

          auto uBegin = js["begin"].get<int>();
          auto uCabInfos = js["u_info"];

          char cabInfo[256] = {0};
          int u_num = 0;
          for (auto jsU : uCabInfos) {
            auto tid = jsU["id"].get<string>();
            auto u_len = jsU["u_len"].get<int>();
            auto sts = jsU["status"].get<int>();

            auto idV = std::strtoull(tid.c_str(), NULL, 16);
            cabInfo[u_num * 10 + 0] = (idV >> 56) & 0xff;
            cabInfo[u_num * 10 + 1] = (idV >> 48) & 0xff;
            cabInfo[u_num * 10 + 2] = (idV >> 40) & 0xff;
            cabInfo[u_num * 10 + 3] = (idV >> 32) & 0xff;
            cabInfo[u_num * 10 + 4] = (idV >> 24) & 0xff;
            cabInfo[u_num * 10 + 5] = (idV >> 16) & 0xff;
            cabInfo[u_num * 10 + 6] = (idV >> 8) & 0xff;
            cabInfo[u_num * 10 + 7] = (idV >> 0) & 0xff;
            cabInfo[u_num * 10 + 8] = u_len;
            cabInfo[u_num * 10 + 9] = sts;
            u_num++;
          }

          rc = SetCabInfo(uBegin, cabInfo, u_num);

        } catch (const exception& e) {
          rc = 3;
        }
        // state = QueryCabInfo;
        state = QueryULed;
        return rc;
      });

  AddTelemetry(
      "3_203_0", "LED控制策略", "string", "",
      [&]() -> shared_ptr<Metric> {
        string nValue = "";

        if (!GetStatusComm()) {
          nValue = "T";
        } else if (collection != 0) {
          nValue = "S";  // stop sample
        } else {
          nValue = led_tac;
        }

        if (std::abs(timeInvalid - prevTime[18]) > ValuePushMax ||
            (nValue != prevTxtValue[18])) {
          if (prevTime[18] == 0) {
            prevTime[18] = timeInvalid + rand() % ValuePushMax;
          } else {
            prevTime[18] = timeInvalid;
          }
          prevTxtValue[18] = nValue;

          if (nValue == "T") {
            return make_shared<Metric>(0);
          } else if (nValue == "S") {
            return make_shared<Metric>(30);
          } else {
            if (nValue.empty()) {
              return nullptr;
            }
            return make_shared<Metric>(nValue);
          }
        }
        return nullptr;
      },
      [&](string args) -> int {
        int rc = SetLedTac(args);
        if (rc == 0) {
          // ReadLedTac();
          led_tac = args;
          Invalidate(0);
          //兼容4.8.5,led灯控制策略更改,4.8.5不返回u位变化,强制模拟U位状态变化
          stateNext = QueryULed;
          state = QueryUStatus;
        }
        return rc;
      });
}

void AssetStrip::PreDispose() {
  // change zigbee node to add status
  collection = 1;
}

void AssetStrip::Dispose() {
  // change zigbee node to add status
  if (channel != nullptr) {
    auto portInfo = channel->PortInfo();
    std::string comName = std::get<0>(portInfo);
    if (0 != access("/dev/i2c-5", F_OK)) {
    if (comName == "COM9" || comName == "COM10") {
      auto& zmng = ZigbeeManager::GetInstance();

      zmng.SetAddStatus(comName, addr, 0);
    }
    }
  }

  for (auto tele : mpTelemetry) {
    MetricManager::GetInstance().DelTelemetry(tele.second);
  }

  ConfigStrip::GetInstance().DeleteStrip(index);

  SPDLOG_DEBUG("strip delete: id:[{0}:{1}] esn:[{2}]", channel->ID(), addr, esn);
  //delete etag template
  for (int i = 0; i < UNum; i++) {
    if ( nullptr != etags[i]){
      etags[i]->Dispose();
    }
  }
}

json AssetStrip::ToJson() {
  json j;
  if(nullptr == channel){
    return j;
  }

  auto portInfo = channel->PortInfo();
  j["esn"] = esn;
  j["rid"] = rid;
  j["name"] = name;
  j["name_prefix"] = name.substr(0, name.rfind(to_string(addr)));
  j["retry"] = tryCnt;
  j["protocol_v"] = version == "" ? "??" : "V" + version;
  j["primary_port"] = std::get<0>(portInfo);
  j["standby_port"] = std::get<1>(portInfo);
  j["w_channel"] = std::get<2>(portInfo);
  j["addr"] = addr;
  j["comm_status"] = GetStatusComm() ? 0 : 1;
  j["collect_status"] = collection;
  j["instal_mode"] =
      (insMod == "") ? "??" : (insMod == "U" ? "上安装" : "下安装");
  std::stringstream ss;
  ss << std::put_time(std::localtime(&timeUpdate), "%H:%M:%S");
  j["time"] = ss.str();  // std::time(nullptr);
  return j;
}

vector<shared_ptr<AbnormalDev>> AssetStrip::GetAbnormalDevs(){
  //GetStatusComm,这也是错误类型.
  vector<shared_ptr<AbnormalDev>> vec;

  if (false == GetStatusComm()){
      auto ab_dev= std::make_shared<AbnormalDev>(AbnormalDev{esn, name, AbnormalDevType::Strip,AbnormalType::StripCommBreak, 0,"7FF", std::time(nullptr)});
      vec.push_back(ab_dev);
  }

  //self_status = "告警，通信异常，U位不匹配，温度异常，EIC异常";
  //self_status = "告警，资产条通信异常，U位不匹配，温度异常，EIC异常";
  auto abnormals = xassets::util::UtilString::splitString(self_status, ",");
  bool skp_flg = true;  //跳过告警字符串
  for(auto &ab : abnormals){
    auto ab_trim  = xassets::util::UtilString::TrimString(ab);
    SPDLOG_DEBUG("--abnormal esn:{0}  ab:{1}", esn, ab_trim);
    if(true != skp_flg){
      AbnormalType ab_t = AbnormalType::MaxType;
      for(int i=0; i< TAG_ERR_COUNT; i++){
        if (0 == ab_trim.compare(TAG_ABNORMAL_MSG[i])){
          ab_t = (AbnormalType)i;
          break;
        }
      }
      auto ab_dev= std::make_shared<AbnormalDev>(AbnormalDev{esn, name, AbnormalDevType::Strip,ab_t, 0,"7FF",timeAbnormalLatest});
      vec.push_back(ab_dev);
    }
    skp_flg = false;
  }

  SPDLOG_DEBUG("--abnormal unum:{0}", UNum);
  for (int i = 0; i < UNum; i++) {
    auto ab_type = etags[i]->GetAbnormalType();
    if (etags[i] != nullptr && ab_type != AbnormalType::MaxType) {
      SPDLOG_DEBUG("--abnormal idx:{0}  id:{1}  type:{2}  ",i,etags[i]->ID(), etags[i]->GetAbnormalType());
      auto ab_dev= std::make_shared<AbnormalDev>(AbnormalDev{esn, name, AbnormalDevType::Tag,ab_type, i+1,TAG_ABNORMAL_CODE[ab_type],timeAbnormalLatest});
      vec.push_back(ab_dev);
    }
  } // todo add tags
  return vec;
}

json AssetStrip::ToGjJson() {
  json j;

  if (!GetStatusComm()) {
    return j;
  }
  if (stripChannelType == 1 && !stripReadDataFinish_) {
    return j;
  }

  j["u_id"] = rid;
  j["u_count"] = UNum;
  j["u_power"] = 0;
  j["version"] = version;
  json jtags;

  for (int i = 0; i < UNum; i++) {
    if (etags[i] != nullptr && etags[i]->IsDummy() == false) {
      jtags.push_back(etags[i]->ToGjJson());
    }
  }
  j["u_status"] = jtags;
  return j;
}
json AssetStrip::ToTXJson() {
  json j;

  if (!GetStatusComm()) {
    return j;
  }
  if (stripChannelType == 1 && !stripReadDataFinish_) {
    return j;
  }

  j["u_id"] = rid;
  j["u_count"] = UNum;
  j["u_power"] = 0;

  json jtags;

  for (int i = 0; i < UNum; i++) {
    if (etags[i] != nullptr && etags[i]->IsDummy() == false) {
      jtags.push_back(etags[i]->ToTXJson());
    }
  }
  j["u_status"] = jtags;
  return j;
}

json AssetStrip::JsonDetial() {
  json js;
  if(nullptr == channel){
    return js;
  }

  json jsBase;
  jsBase["id"] = rid;
  jsBase["name"] = name;
  jsBase["type"] = stripChannelType;  // 1 wired, 2 wireless
  auto port = channel->PortInfo();
  jsBase["primary_port"] = std::get<0>(port);
  jsBase["standby_port"] = std::get<1>(port);
  jsBase["addr"] = addr;
  jsBase["u_length"] = UNum;

  json jsDevice;
  jsDevice["comm_status"] = GetStatusComm() ? 0 : 1;
  jsDevice["signal"] = 0;
  jsDevice["power_status"] = 0;
  jsDevice["self_status"] = self_status;
  jsDevice["red_status"] = 0;
  jsDevice["blue_status"] = 0;
  jsDevice["green_status"] = 0;

  std::stringstream ss;
  ss << std::put_time(std::localtime(&timeUpdate), "%H:%M:%S");
  jsDevice["time"] = ss.str();

  json jsEnv;
  jsEnv["inner_up"]["temperature"] = EnvTxt(envVal[0]);
  jsEnv["inner_up"]["humidity"] = EnvTxt(envVal[6]);
  jsEnv["inner_mid"]["temperature"] = EnvTxt(envVal[1]);
  jsEnv["inner_mid"]["humidity"] = EnvTxt(envVal[7]);
  jsEnv["inner_down"]["temperature"] = EnvTxt(envVal[2]);
  jsEnv["inner_down"]["humidity"] = EnvTxt(envVal[8]);
  jsEnv["out_up"]["temperature"] = EnvTxt(envVal[3]);
  jsEnv["out_up"]["humidity"] = EnvTxt(envVal[9]);
  jsEnv["out_mid"]["temperature"] = EnvTxt(envVal[4]);
  jsEnv["out_mid"]["humidity"] = EnvTxt(envVal[10]);
  jsEnv["out_down"]["temperature"] = EnvTxt(envVal[5]);
  jsEnv["out_down"]["humidity"] = EnvTxt(envVal[11]);
  jsEnv["time"] = ss.str();

  js["base_info"] = jsBase;
  js["dev_status"] = jsDevice;
  js["temp_humi"] = jsEnv;

  return js;
}

jsonF AssetStrip::JsonThGJ(int i, int& err) {
  jsonF js;
  js["u_id"] = rid;

  if (!GetStatusComm() || collection != 0) {
    js["error_code"] = -121;
    err = -121;
    return js;
  }

  int noCount = 0;
  int errCount = 0;
  jsonF u[3];
  for (int j = 0; j < 3; j++) {
    int index = 3 * i + j;
    if (envVal[index] == 0x7fff) {
      u[j]["error_code"] = -120;  //未配置温湿度模块
      noCount++;
    } else if (envVal[index] == 0x7fee) {
      errCount++;
      u[j]["error_code"] = -121;  //温湿度模块异常或掉线
    } else if (envVal[index] == 0xffff) {
      errCount++;
      u[j]["error_code"] = -121;  //温湿度模块异常或掉线
    } else {
      u[j]["error_code"] = 0;
      u[j]["t"] = envVal[index] * 0.01f;
      u[j]["h"] = envVal[index + 6] * 0.01f;
    }
  }

  js["error_code"] = 0;
  err = 0;
  if (noCount == 3) {
    err = -120;
    js["error_code"] = -120;
  }
  if (errCount == 3) {
    err = -121;
    js["error_code"] = -121;
  }

  if (err == 0) {
    js["u_top"] = u[0];
    js["u_mid"] = u[1];
    js["u_bot"] = u[2];
  }
  return js;
}

jsonF AssetStrip::JsonThTX(int i, int& err) {
  jsonF js;
  js["u_id"] = rid;

  if (!GetStatusComm() || collection != 0) {
    js["err_code"] = -121;
    err = -121;
    return js;
  }

  int noCount = 0;
  int errCount = 0;
  jsonF u[3];
  for (int j = 0; j < 3; j++) {
    int index = 3 * i + j;
    if (envVal[index] == 0x7fff) {
      u[j]["err_code"] = -120;  //未配置温湿度模块
      noCount++;
    } else if (envVal[index] == 0x7fee) {
      errCount++;
      u[j]["err_code"] = -121;  //温湿度模块异常或掉线
    } else if (envVal[index] == 0xffff) {
      errCount++;
      u[j]["err_code"] = -121;  //温湿度模块异常或掉线
    } else {
      u[j]["err_code"] = 0;
      u[j]["t"] = envVal[index] * 0.01f;
      u[j]["h"] = envVal[index + 6] * 0.01f;
    }
  }

  js["err_code"] = 0;
  err = 0;
  if (noCount == 3) {
    err = -120;
    js["err_code"] = -120;
  }
  if (errCount == 3) {
    err = -121;
    js["err_code"] = -121;
  }

  if (err == 0) {
    js["u_top"] = u[0];
    js["u_mid"] = u[1];
    js["u_bot"] = u[2];
  }
  return js;
}

string AssetStrip::ESN() { return esn; }
string AssetStrip::RID() { return rid; }
string AssetStrip::ChannelID() {
  if (channel == nullptr) return "";
  return channel->ID();
}

int AssetStrip::Collection(bool enable) {
  int sts = enable ? 0 : 1;

  if (collection != sts) {
    if (collection < 0) {
      if (channel != nullptr) {
        auto pc = dynamic_pointer_cast<PairChannel>(channel);
        if (pc != nullptr) {
          pc->AddPeriod(
              std::dynamic_pointer_cast<Transaction>(shared_from_this()));
        } else {
          auto zc = dynamic_pointer_cast<ZigbeeChannel>(channel);
          if (zc != nullptr) {
            zc->AddCallback(this->addr, std::dynamic_pointer_cast<Transaction>(
                                            shared_from_this()));
          }
        }
      }
    }
    if ((collection == 1) && sts == 0) {
      this->state = StripState::QueryESN;
    }
    collection = sts;
    if (collection != 0) {
      Invalidate(0);
    }
  }
  return 0;
}
vector<shared_ptr<ETag>> AssetStrip::GetTags() {
  vector<shared_ptr<ETag>> vect;

  for (int i = 0; i < UNum; i++) {
    if (etags[i] != nullptr && etags[i]->IsDummy() == false) {
      vect.push_back(etags[i]);
    }
  }
  return vect;
}

bool AssetStrip::Match(const string& pPort, const string& sPort,
                       const string& cSts, const string& addrTxt) {
  // if (state != CheckUChange) {
  //   return false;
  // }
  if(nullptr == channel){
    return false;
  }
  if (pPort != "" || sPort != "") {
    auto portInfo = channel->PortInfo();
    if (pPort != "" && pPort != std::get<0>(portInfo)) return false;

    if (sPort != "" && sPort != std::get<1>(portInfo)) return false;
  }

  if (cSts == "true") {
    if (collection != 0) return false;
  } else if (cSts == "false") {
    if (collection != 1) return false;
  }

  if (addrTxt != "") {
    if (std::to_string(addr) != addrTxt) return false;
  }

  return true;
}

bool AssetStrip::Match(int sts, const string& trid) {
  if(nullptr == channel){
    return false;
  }
  int s = timeout > 3 ? 1 : 0;
  if (sts >= 0 && sts != s) {
    return false;
  }
  if (!trid.empty()) {
    auto portInfo = channel->PortInfo();
    if (rid.find(trid) == string::npos && name.find(trid) == string::npos &&
        std::get<0>(portInfo).find(trid) == string::npos &&
        std::get<1>(portInfo).find(trid) == string::npos) {
      return false;
    }
  }
  return true;
}

int AssetStrip::UpdateAsset(const string& trid) {
  if(nullptr == channel){
    return 2;
  }
  auto txtBuf = trid.c_str();

  int len = trid.size() > 20 ? 20 : trid.size();
  if (len & 0x01) {
    len += 1;
  }
  char buffer[20] = {0};
  for (int i = 0; i < len; i++) {
    buffer[i] = txtBuf[i + 1 - ((i & 0x01) << 1)];
  }
  auto req =
      channel->SetAsync(BuildReqChanAddr(), 0x10, 0x250, 10, const_cast<char*>(buffer), 20);
  if (req == nullptr) return 1;

  auto res = req->Wait(1000);
  if (res == nullptr) {
    return 2;
  }
  if (res->OK()) {
    if (this->esn.compare(trid) == 0 && trid.length() >= 6) {
      this->rid = "PMS" + trid.substr(7);
    } else {
      this->rid = trid;
    }
  }
  state = QueryESN;
  return 0;
}

int AssetStrip::UpdateAsset(int insMOd, bool isAsync) {
  //  string s = insMOd ? "L" : "U";
  //  if (insMod == s) {//当前已处于指定的安装方式，不在下发指令
  //    return 0;
  //  }
  if(nullptr == channel){
    return -2;
  }
  char args[4] = {0};
  args[0] = 0x00;
  args[1] = 0x09;
  args[2] = 0xee;
  args[3] = 0xee;
  if (insMOd != 0) {
    args[2] = 0x11;
    args[3] = 0x11;
  }
  if (stripChannelType == 2) {
    std::this_thread::sleep_for(10ms);
  }

  if (isAsync) {
    auto req = channel->QueryAsync(BuildReqChanAddr(), 0x06, const_cast<char*>(args), 4);
    if (req == nullptr) {
      return -1;
    }
    auto res = req->Wait(1000);
    if (res == nullptr) {
      return -2;
    }
    if (res->OK()) {
      insMod = insMOd ? "L" : "U";
      insModExpt = insMod;
    }
    return 0;
  } else {
    auto resp = channel->Set(addr, 0x06, const_cast<char*>(args), 4);
    if (resp == nullptr) {
      return -2;
    }
    if (resp->OK()) {
      insMod = insMOd ? "L" : "U";
    }
    return 0;
  }
}

int AssetStrip::UpdateAsset(const string& trid, int insMOd, int retry,
                            const string nPrefix) {
  if (trid != rid) {
    auto rc = UpdateAsset(trid);
    if (rc != 0) return rc;
  }

  name = nPrefix + to_string(addr);
  if (mpTelemetry[cid] != nullptr) {
    mpTelemetry[cid]->SetName(name);
    MetricManager::GetInstance().AddTelemetry(mpTelemetry[cid]);
  }
  tryCnt = retry;

  auto rc = UpdateAsset(insMOd);
  if (rc != 0) return rc;

  ConfigStrip::GetInstance().UpdateStrip(index, name, insMod, tryCnt);
  return 0;
}

int AssetStrip::ReadLedTac() {
  if(nullptr == channel){
    return -2;
  }
  auto req = channel->QueryAsync(BuildReqChanAddr(), 0x03, 0x280, 2);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(1000);
  if (resp == nullptr) {
    return -2;
  }
  char temp[4] = {0};
  resp->GetBytes(3, temp, 4);
  std::stringstream ss;
  ss << std::setfill('0') << std::hex;
  for (int i = 0; i < 4; i++) {
    ss << std::setw(2) << static_cast<unsigned>((unsigned char)temp[i]);
  }
  led_tac = ss.str();
  return 0;
}

int AssetStrip::SetLedTac(const string& info) {
  if(nullptr == channel){
    return -4;
  }
  int len = info.size();
  if (len != 8) {
    return -1;
  }

  char args[4] = {0};
  for (int i = 0; i < len; i += 2) {
    string ss = info.substr(i, 2);
    char* end;
    int data = static_cast<int>(strtol(ss.c_str(), &end, 16));
    args[i / 2] = (char)data;
  }

  auto req = channel->SetAsync(BuildReqChanAddr(), 0x10, 0x280, 2, const_cast<char*>(args), 4);
  if (req == nullptr) return -1;

  auto resp = req->Wait(3000);
  if (resp == nullptr) return -2;
  if (resp->OK() == false) {
    return -3;
  }
  return 0;
}

//设置指定U位机柜信息
int AssetStrip::SetCabInfo(int index, const string& id, int uLen, int status) {
  if(nullptr == channel) {
    return -3;
  }
  char args[10] = {0};

  auto idV = std::strtoull(id.c_str(), NULL, 16);
  args[0] = (idV >> 56) & 0xff;
  args[1] = (idV >> 48) & 0xff;
  args[2] = (idV >> 40) & 0xff;
  args[3] = (idV >> 32) & 0xff;
  args[4] = (idV >> 24) & 0xff;
  args[5] = (idV >> 16) & 0xff;
  args[6] = (idV >> 8) & 0xff;
  args[7] = (idV >> 0) & 0xff;
  args[8] = uLen;
  args[9] = status;
  auto req = channel->SetAsync(BuildReqChanAddr(), 0x10, 0x300 + 5 * index, 5, const_cast<char*>(args), 10);
  if (req == nullptr) return -1;

  auto resp = req->Wait(3000);
  if (resp == nullptr) return -2;
  if (resp->OK() == false) {
    SPDLOG_INFO("SetCabInfo Fail:{0}", resp->Dump());
    return -3;
  }

  if (stripChannelType == 2) {
    std::this_thread::sleep_for(5ms);
  }
  return 0;
}

//设置起始地址、指定U位数的机柜信息
int AssetStrip::SetCabInfo(int startIndex, const char* uInfos, int uCnt) {
  if(nullptr == channel){
    return -3;
  }
  char args[256] = {0};

  while ((startIndex < this->UNum) && (uCnt > 0)) {
    int bn = BulkNum;
    if (bn > uCnt) {
      bn = uCnt;
    }
    if (stripChannelType == 2) {
      bn = 5;
    }
    for (int i = 0; i < bn; i++) {
      for (int j = 0; j < 10; j++) {
        args[10 * i + j] = uInfos[10 * i + j];
      }
    }
    auto req = channel->SetAsync(BuildReqChanAddr(), 0x10, 0x300 + 5 * startIndex, 5 * bn, const_cast<char*>(args), 10 * bn);
    if (req == nullptr) return -1;

    auto resp = req->Wait(1000);
    if (resp == nullptr) return -2;
    if (resp->OK() == false) {
      SPDLOG_INFO("SetCabInfo Fail:{0}", resp->Dump());
      return -3;
    }
    if (stripChannelType == 2) {
      std::this_thread::sleep_for(5ms);
    }
    startIndex += bn;
    uCnt -= bn;
  }

  return 0;
}

//设置指定U位的标签信息
int AssetStrip::SetTagInfo(int u_pos, const string& infoBase64) {
  if (nullptr == channel || stripChannelType == 2) {
    return -11;
  }
  string base64Raw;
  try {
    base64Raw = base64_decode(infoBase64, false);
  } catch (const exception& e) {
    return -10;
  }

  auto txtBuf = base64Raw.c_str();
  int datalimit = 1200;
  int dataLen = base64Raw.size() > datalimit ? datalimit : base64Raw.size();
  char buf[255] = {0};
  int index = 0;
  int i_arr[5] = {0, 240, 480, 720, 960};
  while (index < dataLen) {
    //查询标签状态是否写入完成
    auto reqStatus = channel->QueryAsync(BuildReqChanAddr(), ModbusReadBytes, 0x140, 1);
    if (reqStatus == nullptr) {
      return -1;
    }
    auto resStatus = reqStatus->Wait(1000);
    if (resStatus == nullptr) {
      return -2;
    }
    if (resStatus->GetUint16(0) == 0) {
      std::this_thread::sleep_for(100ms);
      continue;
    }

    int maxLen = 240;
    memset(buf, 0, 255);
    int sendLen = dataLen - index < maxLen ? dataLen - index : maxLen;
    memcpy(buf + 9, txtBuf + index, sendLen);

    buf[0] = sendLen + 8;
    buf[1] = 0x03;
    buf[2] = u_pos;
    int i = index / maxLen;
    int dOffset = i_arr[i];
    if (i_arr[i] != index) {
      dOffset = i_arr[i + 1];
    }
    buf[3] = dOffset >> 8;
    buf[4] = dOffset & 0xff;
    buf[5] = dataLen >> 8;
    buf[6] = dataLen & 0xff;
    buf[7] = sendLen >> 8;
    buf[8] = sendLen & 0xff;

    auto req = channel->QueryAsync(BuildReqChanAddr(), 0x43, const_cast<char*>(buf), sendLen + 9);
    if (req == nullptr) {
      return -3;
    }

    auto res = req->Wait(4000);
    if (res == nullptr) {
      return -4;
    }

    if (res->OK() == false) {
      return -5;
    }
    index += sendLen;
    if (index >= datalimit) {
      break;
    }
  }
  return 0;
}

int AssetStrip::ReadTagInfo(int u_pos, string& info64) {
  if (nullptr == channel || stripChannelType == 2) {
    return -1;
  }
  char buf[5] = {0};
  string info = "";
  buf[0] = 0x04;
  buf[1] = 0x02;
  buf[2] = u_pos;
  int i_arr[5] = {0, 240, 480, 720, 960};
  int cur_len = 0;
  for (int i = 0; i < 5; i++) {
    buf[3] = i_arr[i] >> 8;
    buf[4] = i_arr[i] & 0xff;
    auto req = channel->QueryAsync(BuildReqChanAddr(), 0x43, const_cast<char*>(buf), 5);
    if (req == nullptr) {
      return -2;
    }

    auto res = req->Wait(4000);
    if (res == nullptr) {
      return -3;
    }
    int total_len = res->GetUint16(2);
    cur_len += res->GetUint16(3);
    info += res->GetString(8);
    if (total_len <= cur_len) {
      break;
    }
  }
  info64 = base64_encode(info, false);
  return 0;
}

//01 43 09 03 02 16 80 00 01 00 01 31 2ffb
//01 43 08 03 02 16 80 00 01 00 01 2ffb
// interface u_pos from 0, actual begin from 1
int AssetStrip::WaitTagWriteDone(const string& operation, int u_pos) {
  const int maxPollTimes = 30;
  bool sawBusy = false;

  for (int poll = 0; poll < maxPollTimes; poll++) {
    auto reqStatus =
        channel->QueryAsync(BuildReqChanAddr(), ModbusReadBytes, 0x140, 1);
    if (reqStatus == nullptr) {
      SPDLOG_WARN(
          "{0} status request null esn:{1} u_pos:{2} poll:{3}",
          operation, esn, u_pos, poll + 1);
      std::this_thread::sleep_for(100ms);
      continue;
    }

    auto resStatus = reqStatus->Wait(1000);
    if (resStatus == nullptr) {
      SPDLOG_WARN(
          "{0} status response null esn:{1} u_pos:{2} poll:{3}",
          operation, esn, u_pos, poll + 1);
      std::this_thread::sleep_for(100ms);
      continue;
    }

    int status = resStatus->GetUint16(0);
    SPDLOG_DEBUG(
        "{0} status esn:{1} u_pos:{2} status:{3} poll:{4}",
        operation, esn, u_pos, status, poll + 1);
    if (status == 0) {
      sawBusy = true;
    } else if (status == 1) {
      if (sawBusy) {
        return 0;
      }
    } else if (status == 2) {
      SPDLOG_ERROR(
          "{0} failed esn:{1} u_pos:{2} status:{3}",
          operation, esn, u_pos, status);
      return -22;
    } else if (status == 3) {
      SPDLOG_ERROR(
          "{0} timeout esn:{1} u_pos:{2} status:{3}",
          operation, esn, u_pos, status);
      return -23;
    } else {
      SPDLOG_ERROR(
          "{0} illegal status esn:{1} u_pos:{2} status:{3}",
          operation, esn, u_pos, status);
      return -24;
    }
    std::this_thread::sleep_for(100ms);
  }

  SPDLOG_ERROR(
      "{0} status timeout esn:{1} u_pos:{2} saw_busy:{3}",
      operation, esn, u_pos, sawBusy);
  return -25;
}

int AssetStrip::VerifyTagULen(int u_pos, int expectedLen) {
  const int maxReadTimes = 20;
  int actualLen = -1;

  for (int retry = 0; retry < maxReadTimes; retry++) {
    auto req = channel->QueryAsync(
        BuildReqChanAddr(), 4, 0x2000 + (u_pos - 1) * 5, 5);
    if (req != nullptr) {
      auto resp = req->Wait(1000);
      if (resp != nullptr && resp->OK() && resp->GetDataLen() >= 10) {
        actualLen = (resp->GetUint16(4) >> 8) & 0xff;
        if (actualLen == expectedLen) {
          return 0;
        }
      }
    }
    std::this_thread::sleep_for(100ms);
  }

  SPDLOG_ERROR(
      "SetTagULen verify failed esn:{0} u_pos:{1} expected:{2} actual:{3}",
      esn, u_pos, expectedLen, actualLen);
  return -30;
}

int AssetStrip::SetTagUSn(int u_pos, const string& info) {
  if (nullptr == channel || stripChannelType == 2) {
    return -11;
  }
  lock_guard<mutex> lock(tagWriteMtx);

  auto txtBuf = info.c_str();
  int dataLen =  info.length();
  if (dataLen > 30){
      SPDLOG_ERROR("set tag_sn Fail esn:{0} u_pos:{1} sn:{2}", esn, u_pos, info);
    return -12;
  }
  char args[39] = {0};
  args[0] = 8+dataLen;
  args[1] = 3;
  args[2] = u_pos+1;
  args[3] = 0x16;
  args[4] = 0x80;
  args[5] = dataLen >> 8;
  args[6] = dataLen & 0xff;
  args[7] = dataLen >> 8;
  args[8] = dataLen & 0xff;
  memcpy(args + 9, txtBuf, dataLen);

  auto req = channel->QueryAsync(BuildReqChanAddr(), 0x43, const_cast<char*>(args), dataLen+9);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(2000);
  if (resp == nullptr) {
    return -2;
  }

  if (resp->OK() == false) {
    SPDLOG_ERROR("set tag_sn Fail rsp not ok esn:{0} u_pos:{1} sn:{2} rsp:{4}", esn, u_pos, info,resp->OK());
    return -3;
  }

  string reqhead(args+1, 8);
  char rsp_body[8] = {0};
  if(8 == resp->GetBytes(3,rsp_body,8) && 0 == memcmp(args+1, rsp_body,8)) {
    SPDLOG_DEBUG("set tag_sn rsp ok esn:{0} u_pos:{1} sn:{2} ", esn, u_pos, info);
    return WaitTagWriteDone("SetTagUSn", u_pos + 1);
  }
  return -4;
}

string AssetStrip::ReadTagUSn(int u_pos) {
  if ( stripChannelType == 2) {
    return "";
  }
  char buf[5] = {0};
  string info = "";
  buf[0] = 0x04;
  buf[1] = 0x02;
  buf[2] = u_pos+1;
  buf[3] = 0x16;
  buf[4] = 0x80;
  if(nullptr == channel){
    return "";
  }
  auto req = channel->QueryAsync(BuildReqChanAddr(), 0x43, const_cast<char*>(buf), 5);
  if (req == nullptr) {
    return "";
  }
  auto rsp = req->Wait(2200);
  if (nullptr == rsp){
    SPDLOG_ERROR("get tag_sn Fail rsp null addr:{0} esn:{1} u_pos:{2}  master_port:{3}  pair_channel_idx:{4}",addr, esn,u_pos, masterPort,  pair_channel_idx);
    // SwitchPairChannel();
    return "";
  }
  if (( false == rsp->OK()) || (rsp->GetDataLen() <=8)) {
    SPDLOG_ERROR("get tag_sn Fail rsp not ok esn:{0} u_pos:{1} ok:{2} ", esn, u_pos+1, rsp->OK());
    return "";
  }

  return rsp->GetString(8);
}

int AssetStrip::SetTagULen(int u_pos, int len) {
  if (nullptr == channel || stripChannelType == 2) {
    return -10;
  }
  if (len < 0 || len > 255) {
    return -11;
  }
  lock_guard<mutex> lock(tagWriteMtx);

  char args[10] = {0};
  args[0] = 9;
  args[1] = 3;
  args[2] = u_pos;
  args[3] = 0x12;
  args[4] = 0xc0;
  args[5] = 0;
  args[6] = 1;
  args[7] = 0;
  args[8] = 1;
  args[9] = len;

  auto req = channel->QueryAsync(BuildReqChanAddr(), 0x43, const_cast<char*>(args), 10);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(1000);
  if (resp == nullptr) {
    SPDLOG_ERROR("SetTagULen Resp Null");
    return -2;
  }

  if (resp->OK() == false) {
    SPDLOG_ERROR("SetTagULen Fail:{0}", resp->Dump());
    return -3;
  }

  char rspBody[8] = {0};
  if (8 != resp->GetBytes(3, rspBody, 8) ||
      0 != memcmp(args + 1, rspBody, 8)) {
    SPDLOG_ERROR(
        "SetTagULen response mismatch esn:{0} u_pos:{1} len:{2}",
        esn, u_pos, len);
    return -4;
  }

  int rc = WaitTagWriteDone("SetTagULen", u_pos);
  if (rc != 0) {
    return rc;
  }
  return VerifyTagULen(u_pos, len);
}

bool AssetStrip::CheckUpgrade() {
  auto& fm = FirmwareManager::GetInstance();
  auto verNum = fm.GetVersion();
  int  frmVerSub = verNum & 0xff;

  std::string assVerStr = version.substr(version.rfind('.')+1);

  try{
    int assVerSub = stoi(assVerStr );
    if(((frmVerSub >= 20) && (assVerSub >=20)) ||
        ((frmVerSub < 20) && (assVerSub < 20))){
          return true;
        }else{
          return false;
        }
  }catch(...){
    SPDLOG_ERROR("asset version:{0} sub:{1} trans to int failed", version, assVerStr);
  }
  return false;
}

int AssetStrip::Upgrade(int state) {
  if (state < 0) {
    return upgradeSts;
  }
  upgradeSts = state;
  return 0;
}

int AssetStrip::MasterPort() { return masterPort; }

void AssetStrip::SwitchPairChannel(){
  if(nullptr == channel) {
    return;
  }
  auto pInfo = channel->PortInfo();
  string mport = std::get<0>(pInfo);
  string sport = std::get<1>(pInfo);
  SPDLOG_INFO("strip:{0} esn:{1} mport:{2} sport:{3}",  addr,esn, mport, sport);
  if("" == sport || "" == mport) {
    SPDLOG_ERROR("strip_addr:{0} esn:{1} can not switch pairchannel to empty",  addr,esn);
    return;
  }

  if(0 == pair_channel_idx){
    pair_channel_idx = 1;
  }else{
    pair_channel_idx = 0;
  }
}

int AssetStrip::BuildReqChanAddr(){
  // SPDLOG_DEBUG(" --- BuildReqChanAddr parichannel: channel:{0} addr:{1}",pair_channel_idx, addr);
  return (pair_channel_idx << 8) | addr;
  if(masterPort >= 8)
  {
    // SPDLOG_DEBUG("BuildReqChanAddr zigbee:{0}", addr);
    return addr;
  }else{
    // SPDLOG_DEBUG("BuildReqChanAddr parichannel: channel:{0} addr:{1}",pair_channel_idx, ( (pair_channel_idx << 8) | addr));
    return (pair_channel_idx << 8) | addr;
  }
}

bool AssetStrip::GetStatusComm() {
  if (stripChannelType == 2) {
    if (0 == access("/dev/i2c-5", F_OK)) {
      return true;
    }
    auto& zmng = ZigbeeManager::GetInstance();
    if(nullptr == channel){
      return false;
    }
    auto portInfo = channel->PortInfo();
    if (zmng.GetNodeStatusComm(std::get<0>(portInfo), addr, 0) == 0) {
      return true;
    }
    return false;
  } else {
    if (timeout > MaxTimeout) {
      return false;
    }
  }
  return true;
}

int AssetStrip::SetLed(int index, int state) {
  if (index >= 0 && index < 64) {
    if (addr < -255) {
      ledSet[index] = -110;
    } else if (state == -2) {
      ledSet[index] = -2;
    } else if (!GetStatusComm()) {
      ledSet[index] = -100;
    } else {
      if (index < UNum) {
        if (state > 12 || state < 0) {
          ledSet[index] = -112;  // invalid value
        } else {
          ledSet[index] = state + 1;
          ledSet[63] = index + 1;
        }
      } else {
        ledSet[index] = -111;  // u dosnot exit
      }
    }
  }

  return 0;
}

int AssetStrip::ResetLed() {
  for (int i = 0; i < 63; i++) {
    ledSet[i] = 0;
  }
  return 0;
}

bool AssetStrip::LedDone() {
  if (ledSet[63] == 0) return true;
  for (int i = 0; i < UNum; i++) {
    if (ledSet[i] > 0 && ledSet[i] < 100) {
      return false;
    }
  }
  ledSet[63] = 0;
  return true;
}

int AssetStrip::LedResult() {
  for (int i = 0; i < 63; i++) {
    if ((ledSet[i] != 0) && (ledSet[i] != 0x7f)) {
      return ledSet[i];
    }
  }

  return 0;
}

json AssetStrip::LedJson() {
  json js;
  auto uSts = json::array();
  js["u_id"] = rid;
  for (int i = 0; i < 63 - 1; i++) {
    if (ledSet[i] != 0) {
      json utag;
      utag["index"] = i + 1;
      utag["err_code"] =
          (ledSet[i] == 0x7f) ? 0 : (ledSet[i] > 0 ? -5 : ledSet[i]);
      uSts.push_back(utag);
    }
  }
  js["u_status"] = uSts;

  return js;
}

int AssetStrip::Invalidate(int mod) {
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

    for (int i = 0; i < UNum; i++) {
      if (etags[i] != nullptr) {
        etags[i]->Invalidate(mod);
      }
    }
  }
  return 0;
}

string AssetStrip::EnvTxt(int val) {
  if (val >= 0x7fff) return "--";
  if (val == 0x7fee) return "Error";
  stringstream ss;
  ss << fixed << setprecision(2) << val * 0.01f;
  return ss.str();
}

shared_ptr<Metric> AssetStrip::GetEnvMetric(int index) {
  int nValue = 0;

  if (!GetStatusComm()) {
    nValue = 0xf000;
  } else if (collection != 0) {
    nValue = 0xf41e;  // stop sample
  } else if (envVal[index] == 0x7fee) {
    nValue = 0xf803;  // not normal value
  } else {
    nValue = envVal[index];
  }

  int EnvDiffMax = TempeDiffMax;
  if (index >= 6) {
    EnvDiffMax = HumiDiffMax;
  }
  if ((std::abs(timeInvalid - prevTime[index]) > ValuePushMax) ||
      std::abs(nValue - prevValue[index]) > EnvDiffMax) {
    if (prevTime[index] == 0) {
      prevTime[index] = timeInvalid + rand() % ValuePushMax;
    } else {
      prevTime[index] = timeInvalid;
    }
    prevValue[index] = nValue;

    if (nValue >= 0xf000) {
      return make_shared<Metric>(nValue & 0xff);
    } else {
      return make_shared<Metric>(EnvTxt(nValue));
    }
  }
  return nullptr;
}

void AssetStrip::AddTelemetry(string parentId,
                              function<shared_ptr<Metric>()> getter) {
  auto telem = std::make_shared<Telemetry>(parentId, cid, name, getter);

  telem->SetBordType("2.2.2.1.1.1.18");
  mpTelemetry[cid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void AssetStrip::AddTelemetry(string id, string name, string vtype, string unit,
                              function<shared_ptr<Metric>()> getter) {
  auto tid = cid + "_" + id;
  auto telem =
      std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit, getter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void AssetStrip::AddTelemetry(string id, string name, string vtype, string unit,
                              function<shared_ptr<Metric>()> getter,
                              function<int(string)> setter) {
  auto tid = cid + "_" + id;
  auto telem = std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit,
                                           getter, setter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

int AssetStrip::DoUpgrade() {
  auto& fm = FirmwareManager::GetInstance();

  if (masterPort >= 8) {  // zigbee mode ,stop sample(heartbeat)
    SPDLOG_DEBUG("{0} upgrade: stop sample", esn);
    char settings[] = {0x00, 0x00};  // stop
    auto req = channel->SetAsync(addr, 0x10, 0x0010, 1, settings, 2);

    auto resp = req->Wait(500);

    realCollec = 1;
  }
  SPDLOG_DEBUG("{0} upgrade: begin", esn);
  auto firmFrm = fm.GetBegin(masterPort);
  auto args = std::get<0>(firmFrm);
  auto len = std::get<1>(firmFrm);
  auto resp = channel->Set(addr, 0x41, args, len);
  if (resp == nullptr) {
    upgradeSts = -1;
    return 0;
  }
  int frmNum = 1;
  while (true) {
    SPDLOG_DEBUG("{0} upgrade: frame[{1}]", esn, frmNum);
    firmFrm = fm.GetData(masterPort);
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    if (args == nullptr) {
      break;
    }
    resp = channel->Set(addr, 0x41, args, len);
    if (resp == nullptr) {
      upgradeSts = -2;
      break;
    }
    upgradeSts = frmNum > 1 ? frmNum - 1 : frmNum;

    frmNum++;
  }
  if (upgradeSts < 0) {
    return 0;
  }

  SPDLOG_DEBUG("{0}  upgrade: finish", esn);
  firmFrm = fm.GetFinish(masterPort);
  args = std::get<0>(firmFrm);
  len = std::get<1>(firmFrm);
  resp = channel->Set(addr, 0x41, args, len);
  if (resp == nullptr) {
    upgradeSts = -3;
    return 0;
  }
  SPDLOG_DEBUG("{0}  upgrade: active", esn);
  firmFrm = fm.GetActive(masterPort);
  args = std::get<0>(firmFrm);
  len = std::get<1>(firmFrm);
  resp = channel->Set(addr, 0x41, args, len);
  if (resp == nullptr) {
    // upgradeSts = -4;
    // return 0;
  }
  upgradeSts = 0;
  state = QueryESN;
  std::this_thread::sleep_for(2000ms);  // smaller??
  return 0;
}

static int zero_string = 0;
//call this fun
int AssetStrip::DO() {
  if(nullptr == channel){
    return 0;
  }
  auto pc = dynamic_pointer_cast<PairChannel>(channel);
  auto rc = 0;
  // auto& eLedMng = ETagLedManager::GetInstance();
  if (LedDone() == false) {
    char args[256];

    //灯的关系的映射:腾讯标准ledstatus[0-3],共济标准是[0-8], ledSet[] value:=0
    //代表设置OK，正数代表要设置的数字，-号代表设置失败 把标准平移到 [1-4]
    //把共济标准平移到x+5 即:[5-13]
    int valMap[] = {
        0x00, 0x01, 0x10, 0x02, 0x20, 0x01, 0x10,
        0x02, 0x20, 0x11, 0x22, 0x12, 0x21, 0x00,
    };
    int uLen = 0;
    int uStart = 0;
    int8_t ledSetLocal[64];
    for (int i = 0; i < 64; i++) {
      ledSetLocal[i] = ledSet[i];
    }
    for (int i = 0; i < UNum; i++) {
      if (ledSetLocal[i] <= 0 || ledSetLocal[i] > 13) {
        if (uLen > 0) break;
      } else {
        if (uLen == 0) {
          uStart = i;
          int regStart = 0x0100 + i;
          args[0] = (regStart >> 8) & 0xff;
          args[1] = regStart & 0xff;
        }
        int ledState = valMap[ledSetLocal[i]];
        args[5 + uLen * 2] = (ledState >> 8) & 0xff;
        args[6 + uLen * 2] = (ledState)&0xff;
        uLen++;
      }
    }
    if (uLen > 0) {
      args[2] = 0;
      args[3] = uLen;
      args[4] = uLen * 2;
      auto ledResp = pc->Set(BuildReqChanAddr(), 0x10, args, 5 + uLen * 2);
      if (ledResp != nullptr && ledResp->OK()) {
        for (int i = 0; i < uLen; i++) {
          auto tag = etags[i + uStart];
          if (tag != nullptr) {
            tag->Update(valMap[ledSetLocal[i + uStart]]);
          }
          ledSet[i + uStart] = 0x7f;
          ledSetLocal[i + uStart] = 0;
        }
      } else {
        for (int i = 0; i < uLen; i++) {
          ledSet[i + uStart] = -5;
          ledSetLocal[i + uStart] = -5;
        }
      }
      if (version.find("4.6") != 0) {
        ledSetFlag = true;
      }
    }

    return 0;
  }

  if (upgradeSts > 0) {
    return DoUpgrade();
  }

  if (collection != 0) {
    std::this_thread::sleep_for(10ms);
    return 0;
  }
  switch (state) {
    case QueryESN: {  // query esn
      if(nullptr == pc){
        SPDLOG_ERROR("QueryESN channel is null");
        timeout ++;
        break;
      }
      auto resp = pc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x200, 10);
      if (resp != nullptr) {
        timeout = 0;
        esn = resp->GetCString();
        //如果读到esn为空,则多读几次
        if ("" == esn && zero_string < tryCnt) {
          state = QueryESN;
          zero_string++;
          break;
        }
        zero_string = 0;

        if (resetNum == 0) {
          state = QueryRID;
        } else {
          state = QueryInfo;
        }

      } else {
        timeout++;
      }
    } break;
    case QueryRID: {
      if(nullptr == pc){
        SPDLOG_ERROR("QueryESN channel is null");
        timeout++;
        break;
      }
      auto resp = pc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x250, 10);
      if (resp != nullptr) {
        timeout = 0;
        auto trid = resp->GetCString();

        if (esn == trid && trid.length() >= 6) {
          rid = "PMS" + trid.substr(7);
        } else {
          rid = trid;
        }

        state = QueryInfo;
      } else {
        timeout++;
      }
      break;
    }
    case QueryInfo: {  // query ,u ,version
      if(nullptr == pc){
        SPDLOG_ERROR("QueryESN channel is null");
        timeout ++;
        break;
      }
      auto resp = pc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x00, 10);
      if (resp != nullptr) {
        timeout = 0;

        stripType = resp->GetUint16(0);
        SPDLOG_INFO("ESN:{0} stripType{1}", esn.c_str(), stripType);
        UNum = resp->GetUint16(3);
        if (UNum > 64) {
          UNum = 64;
        }
        // if (stripType == 4) {  //独体资产条
        //   for (int i = 0; i < UNum; i++) {
        //     if (i == 1) {
        //       if (etags[i] == nullptr) {
        //         etags[i] = make_shared<ETag>(esn, cid, i);
        //       } else {
        //         etags[i]->Update(esn);
        //       }
        //     } else {
        //       etags[i] = make_shared<ETag>();
        //     }
        //   }
        // } else
        {  //不对独体资产条做特殊处理
          for (int i = 0; i < UNum; i++) {
            if (etags[i] == nullptr) {
              etags[i] = make_shared<ETag>(esn, cid, i);
            } else {
              etags[i]->Update(esn);
            }
          }
        }
        int versionValue = -1;
        auto verNum = resp->GetUint16(4);
        switch (verNum >> 8) {
          case 0x3c:
            version = "4.6." + to_string(verNum & 0xff);
            if (versionWant == "V4.8") {
              versionValue = 0;
            }
            break;
          case 48:
            version = "4.8." + to_string(verNum & 0xff);
            if (versionWant == "V4.6") {
              versionValue = 1;
            }
            break;
          case 46:
            version = "4.6." + to_string(verNum & 0xff);
            if (versionWant == "V4.8") {
              versionValue = 0;
            }
            break;
        }

        for (int i = 0; i < UNum; i++) {
          if (etags[i] != nullptr) {
            etags[i]->SetVersion(version);
          }
        }

        if (versionValue >= 0 && versionSwitch < 3) {
          char args[4];
          args[0] = 0x00;
          args[1] = 0x06;
          args[2] = 0;
          args[3] = versionValue;
          if(nullptr == pc){
            SPDLOG_ERROR("switch version channel is null");
            timeout ++;
            break;
          }
          resp = pc->Set(BuildReqChanAddr(), 0x06, args, 4);
          versionSwitch++;
          SPDLOG_DEBUG("version switch: id:[{0}:{1}] esn:[{2}] ver:[{3}] ",
                       channel->ID(), addr, esn, versionWant);
          return 0;
        }

        auto insV = resp->GetUint16(9);
        if (insV == 0xeeee) {
          insMod = "U";
        } else if (insV == 0x1111) {
          insMod = "L";
        } else {
          insMod = "";
        }

        if (insModExpt != insMod && insModExpt != "") {
          int tempMod = insModExpt == "U" ? 0 : 1;
          UpdateAsset(tempMod, false);
        }
        if(nullptr != channel){
        SPDLOG_DEBUG(
            "strip info: id:[{0}:{1}] esn:[{2}] ver:[{3}] u:[{4}] ins:{5}",
            channel->ID(), addr, esn, version, UNum, insMod);
        }

        state = QuerySelfCheck;

        ConfigStrip::GetInstance().UpdateStrip(index, esn, insMod, version);
      } else {
        timeout++;
      }
    } break;
    case QuerySelfCheck: {
      if(nullptr == pc){
        SPDLOG_ERROR("QuerySelfCheck channel is null");
        timeout ++;
        break;
      }
      auto resp = pc->Query(BuildReqChanAddr(), 02, 0x140, 8);
      if (resp != nullptr) {
        timeout = 0;
        self_status = "";
        for (int index = 0; index < 8; index++) {
          //just for abnormal test
          // if (1 || resp->GetBit(index)) {
          if (resp->GetBit(index)) {
            if (self_status.size() == 0) {
              self_status += "告警";
              timeAbnormalLatest = std::time(nullptr);
            }
            self_status += index == 0 ? ", 资产条通信异常" : "";
            self_status += index == 1 ? ", U位不匹配" : "";
            self_status += index == 2 ? ", 温度异常" : "";
            self_status += index == 3 ? ", EIC异常" : "";
          }
        }
        if (self_status.size() == 0) {
          self_status = "正常";
        }
        state = QueryUStatus;
      } else {
        timeout++;
      }

      break;
    }
    case QueryUStatus: {
      // SPDLOG_DEBUG("strip status:{0}", channel->ID());
      int leftNum = UNum;
      int index = 0;

      //query sn
      for (int i = uQueryed; i < UNum; i++){
        if(1 == collection){
          return 1;
        }
        if(nullptr != etags[i] && "" != etags[i]->ID() && "FFFFFFFFFFFFFFFF" != etags[i]->ID() ){ //FF** no tag no read
          auto usn = ReadTagUSn(i);
          if(nullptr != etags[i]){
            etags[i]->UpdateSn(usn);
          }
          // etags[i]->UpdateSn(ReadTagUSn(i));
          std::this_thread::sleep_for(100ms);
        }
         uQueryed +=1;
         if(0 == uQueryed % 5){
           break;
         }
      }
      //没有读完
      if(uQueryed != UNum){
        state = QueryUStatus;
      }else{
        uQueryed = 0;
        while (leftNum > 0) {
          int qNum = BulkNum;
          if (qNum > leftNum) {
            qNum = leftNum;
          }
          if(nullptr == pc){
            timeout ++;
            leftNum -= qNum;
            index++;
            continue;
          }
          if (version.find("4.8") == 0) {
            auto resp =
                pc->Query(BuildReqChanAddr(), 4, 0x2000 + index * 5 * BulkNum, qNum * 5);
            if (resp != nullptr) {
              timeout = 0;
              for (int i = 0; i < qNum; i++) {
                auto tag = etags[index * BulkNum + i];
                if (tag != nullptr) {
                  tag->Update(
                      resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                      resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                      resp->GetUint16(4 + i * 5));
                }
              }
            } else {
              timeout++;
            }
          } else {
            auto resp = pc->Query(BuildReqChanAddr(), 4, 0 + index * 4 * BulkNum, qNum * 4);
            if (resp != nullptr) {
              timeout = 0;
              for (int i = 0; i < qNum; i++) {
                auto tag = etags[index * BulkNum + i];
                if (tag != nullptr) {
                  tag->Update(
                      resp->GetUint16(0 + i * 4), resp->GetUint16(1 + i * 4),
                      resp->GetUint16(2 + i * 4), resp->GetUint16(3 + i * 4), 0);
                }
              }
            } else {
              timeout++;
            }
          }

          leftNum -= qNum;
          index++;
        }
        if (stateNext == CheckUChange) {
          stateNext = QueryESN;
          state = CheckUChange;
        } else {
          state = QueryULed;
        }
      }
    } break;
    case QueryULed: {
      auto resp = pc->Query(BuildReqChanAddr(), 3, 0x100, UNum);
      if (resp != nullptr) {
        timeout = 0;
        for (int i = 0; i < UNum; i++) {
          auto tag = etags[i];
          if (tag != nullptr) {
            tag->Update(resp->GetUint16(i) & 0xff);
          }
        }
        state = CheckUChange;
        if (version.find("4.8") == 0) {
          state = QueryCabInfo;
        }
      } else {
        timeout++;
      }
      break;
    }
    case QueryCabInfo: {
      int leftNum = UNum;
      int index = 0;
      while (leftNum > 0) {
        int qNum = BulkNum;
        if (qNum > leftNum) {
          qNum = leftNum;
        }
        if(nullptr == pc){
          SPDLOG_ERROR("QueryCabInfo channel is null");
          leftNum -= qNum;
          index++;
          timeout ++;
          continue;
        }
        auto resp = pc->Query(BuildReqChanAddr(), 3, 0x300 + index * 5 * BulkNum, qNum * 5);
        if (resp != nullptr) {
          timeout = 0;
          for (int i = 0; i < qNum; i++) {
            auto tag = etags[index * BulkNum + i];
            if (tag != nullptr) {
              tag->UpdateCabInfo(
                  resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                  resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                  resp->GetUint16(4 + i * 5));
            }
          }
        } else {
          timeout++;
        }

        leftNum -= qNum;
        index++;
      }
      state = QueryLedTac;
      break;
    }
    case QueryLedTac: {
      if(nullptr == channel){
        SPDLOG_ERROR("QueryLedTac channel is null");
        timeout++;
        break;
      }
      auto resp = channel->Query(BuildReqChanAddr(), 0x03, 0x280, 2);
      if (resp != nullptr) {
        timeout = 0;
        char temp[4] = {0};
        resp->GetBytes(3, temp, 4);
        std::stringstream ss;
        ss << std::setfill('0') << std::hex;
        for (int i = 0; i < 4; i++) {
          ss << std::setw(2) << static_cast<unsigned>((unsigned char)temp[i]);
        }
        led_tac = ss.str();
        state = CheckUChange;
        resetNum++;
      } else {
        timeout++;
      }
    } break;
    case CheckUChange: {
      stripReadDataFinish_ = true;
      if (qcUSts < 20) {
        qcUSts++;
        if(nullptr == pc){
          SPDLOG_ERROR("CheckUChange channel is null");
          timeout++;
          break;
        }
        auto resp = pc->Query(BuildReqChanAddr(), 02, 0x100, UNum);
        if (resp != nullptr) {
          timeUpdate = std::time(nullptr);
          timeout = 0;

          int tagChNum = 0;
          for (int index = 0; index < UNum; index++) {
            if (resp->GetBit(index)) {
              tagChNum++;
            }
          }

          if (tagChNum >= 10) {
            stateNext = QueryULed;
            state = QueryUStatus;
          } else {
            for (int index = 0; index < UNum; index++) {
              if (resp->GetBit(index) || ledSetFlag) {  // etag changed
                if(1 == collection){
                  return 1;
                }
                auto tag = etags[index];
                if (tag != nullptr) {
                  //query sn first
                  auto usn = ReadTagUSn(index);
                  if(nullptr != tag){
                    tag->UpdateSn(usn);
                  }
                  // tag->UpdateSn(ReadTagUSn(index));
                  std::this_thread::sleep_for(100ms);
                  if(nullptr == pc){
                    timeout++;
                    continue;
                  }
                  if (version.find("4.8") == 0) {
                    auto resp1 = pc->Query(BuildReqChanAddr(), 4, 0x2000 + index * 5, 5);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0), resp1->GetUint16(1),
                                  resp1->GetUint16(2), resp1->GetUint16(3),
                                  resp1->GetUint16(4));
                      SPDLOG_INFO("strip:{0} u:{1} changed to {2}", esn, index,
                                  tag->ID());
                    }

                    // query lamp state
                    resp1 = pc->Query(BuildReqChanAddr(), 3, 0x100 + index, 1);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0) & 0xff);
                    }

                  } else if ((version.find("4.6") == 0)) {
                    auto resp1 = pc->Query(BuildReqChanAddr(), 4, 0 + index * 4, 4);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0), resp1->GetUint16(1),
                                  resp1->GetUint16(2), resp1->GetUint16(3), 0);
                      SPDLOG_INFO("strip:{0} u:{1} changed to {2}", esn, index,
                                  tag->ID());
                    }

                    // query lamp state
                    resp1 = pc->Query(BuildReqChanAddr(), 3, 0x100 + index, 1);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0) & 0xff);
                    }
                  }
                }
              }
            }
            ledSetFlag = false;
          }

        } else {
          timeout++;
        }
      } else {
        qcUSts = 0;
        auto resp = pc->Query(BuildReqChanAddr(), 04, 0x100, 12);  // query temprature
        if (resp != nullptr && resp->GetDataLen() == 24) {
          timeEnvUpdate = std::time(nullptr);
          // SPDLOG_ERROR("stripType:{0}", stripType);
          if (stripType != 4 && UNum != 3) {
            for (int i = 0; i < 12; i++) {
              auto env = resp->GetUint16(i);
              envVal[i] = env;
            }
          } else {
            //独体条做特殊处理

            if (UNum == 3) {
              //独体条3U做特殊处理
              resp->SplitData();
              envVal[0] = resp->GetUint16(0);
              envVal[6] = resp->GetUint16(1);
            } else {
              for (int i = 3; i < 6; i++) {
                auto env1 = resp->GetUint16(i);
                auto env2 = resp->GetUint16(i + 6);
                envVal[i] = env1;
                envVal[i + 6] = env2;
              }
              if (insMod != "") {
                if (insMod == "U") {
                  envVal[0] = resp->GetUint16(0);
                  envVal[6] = resp->GetUint16(6);
                  envVal[1] = envVal[0];
                  envVal[7] = envVal[6];
                  envVal[2] = envVal[0];
                  envVal[8] = envVal[6];
                } else {
                  envVal[0] = resp->GetUint16(2);
                  envVal[6] = resp->GetUint16(8);
                  envVal[1] = envVal[0];
                  envVal[7] = envVal[6];
                  envVal[2] = envVal[0];
                  envVal[8] = envVal[6];
                }
              }
            }
          }
        }

        Invalidate(0);
        for (int index = 0; index < UNum; index++) {
          auto tag = etags[index];
          if (tag != nullptr) {
            tag->Update();
          }
        }
      }

    } break;

    default:
      break;
  }
  int switch_th = (tryCnt > 2) ? (tryCnt - 1) : 2;
  if(timeout > switch_th){
    SPDLOG_DEBUG("strip addr:{0} pairchannel switch from:{1} to another ",addr, pair_channel_idx);
    SwitchPairChannel();
  }
  if (timeout == tryCnt + 1) {
    state = QueryESN;

    Invalidate(0);
  }
  return rc;
}

int AssetStrip::DO(std::shared_ptr<Response> resp) {
  auto zc = dynamic_pointer_cast<ZigbeeChannel>(channel);
  char buffer[128];
  if (zc == nullptr) return 0;
  if (resp == nullptr) {
    if (upgradeSts > 0) {
      return DoUpgrade();
    }
    if (collection != realCollec) {
      // std::this_thread::sleep_for(10ms);

      if (collection == 0) {
        char settings[] = {0x00, 0x01};
        auto req = zc->SetAsync(addr, 0x10, 0x0010, 1, settings, 2);

        auto resp = req->Wait(1000);
        if (resp == nullptr) {
          return 0;
        }
        realCollec = 0;  // start sample

      } else {
        char settings[] = {0x00, 0x00};  // stop
        auto req = zc->SetAsync(addr, 0x10, 0x0010, 1, settings, 2);

        auto resp = req->Wait(1000);
        if (resp == nullptr) {
          return 0;
        }
        collection = 1;
        realCollec = 1;
      }
      return 0;
    }
    if (collection != 0) {
      std::this_thread::sleep_for(2ms);
      return 0;
    }
    switch (state) {
      case QueryESN: {  // query esn

        auto resp = zc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x200, 10);
        if (resp != nullptr && resp->OK()) {
          timeout = 0;
          esn = resp->GetCString();
          if (resetNum == 0) {
            state = QueryRID;
          } else {
            state = QueryInfo;
          }

          // change zigbee node to add status
          auto& zmng = ZigbeeManager::GetInstance();
          auto portInfo = zc->PortInfo();

          zmng.SetAddStatus(std::get<0>(portInfo), addr, 1);
        } else {
          timeout++;
        }
      } break;
      case QueryRID: {
        auto resp = zc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x250, 10);
        if (resp != nullptr && resp->OK()) {
          timeout = 0;
          auto trid = resp->GetCString();

          if (esn == trid && trid.length() >=6 ) {
            rid = "PMS" + trid.substr(7);
          } else {
            rid = trid;
          }

          state = QueryInfo;
        } else {
          timeout++;
        }
        break;
      }
      case QueryInfo: {  // query ,u ,version

        auto resp = zc->Query(BuildReqChanAddr(), ModbusReadBytes, 0x00,
                              17);  //将后面的间隔时间、使能开关等读取回来
        if (resp != nullptr && resp->OK()) {
          timeout = 0;

          UNum = resp->GetUint16(3);
          if (UNum > 64) {
            UNum = 64;
          }
          for (int i = 0; i < UNum; i++) {
            if (etags[i] == nullptr) {
              etags[i] = make_shared<ETag>(esn, cid, i);
            } else {
              etags[i]->Update(esn);
            }
          }
          int versionValue = -1;
          auto verNum = resp->GetUint16(4);
          switch (verNum >> 8) {
            case 0x3c:
              version = "4.6." + to_string(verNum & 0xff);
              if (versionWant == "V4.8") {
                versionValue = 0;
              }
              break;
            case 48:
              version = "4.8." + to_string(verNum & 0xff);
              if (versionWant == "V4.6") {
                versionValue = 1;
              }
              break;
            case 46:
              version = "4.6." + to_string(verNum & 0xff);
              if (versionWant == "V4.8") {
                versionValue = 0;
              }
              break;
            case 50:
              version = "5.0." + to_string(verNum & 0xff);
              if (versionWant == "V5.1") {
                versionValue = 0;
              }
              break;
            case 51:
              version = "5.1." + to_string(verNum & 0xff);
              if (versionWant == "V5.0") {
                versionValue = 1;
              }
              break;
            default:
              return 0;
          }

          if (versionValue >= 0 && versionSwitch < 3) {
            char args[4];
            args[0] = 0x00;
            args[1] = 0x06;
            args[2] = 0;
            args[3] = versionValue;

            resp = zc->Set(addr, 0x06, args, 4);
            versionSwitch++;
            if(nullptr != channel) {
            SPDLOG_DEBUG("version switch: id:[{0}:{1}] esn:[{2}] ver:[{3}] ", channel->ID(), addr, esn, versionWant);
            }
            return 0;
          }
          auto insV = resp->GetUint16(9);

          if (insV == 0xeeee) {
            insMod = "U";
          } else if (insV == 0x1111) {
            insMod = "L";
          } else {
            insMod = "";
          }

          if (insModExpt != insMod && insModExpt != "") {
            int tempMod = insModExpt == "U" ? 0 : 1;
            UpdateAsset(tempMod, false);
          }

          realCollec = resp->GetUint16(16);
          if(nullptr != channel){
          SPDLOG_DEBUG(
              "strip info: id:[{0}:{1}] esn:[{2}] ver:[{3}] u:[{4}] ins:{5}",
              channel->ID(), addr, esn, version, UNum, insMod);
          }
          state = QuerySelfCheck;

          ConfigStrip::GetInstance().UpdateStrip(index, esn, insMod, version);
        } else {
          timeout++;
        }
      } break;
      case QuerySelfCheck: {
        auto resp = zc->Query(BuildReqChanAddr(), 02, 0x140, 8);
        if (resp != nullptr) {
          timeout = 0;
          self_status = "";
          for (int index = 0; index < 8; index++) {
            if (resp->GetBit(index)) {
              if (self_status.size() == 0) {
                self_status += "告警";
              }
              self_status += index == 0 ? ",资产条通信异常" : "";
              self_status += index == 1 ? ",U位不匹配" : "";
              self_status += index == 2 ? ",温度异常" : "";
              self_status += index == 3 ? ",EIC异常" : "";
            }
          }
          if (self_status.size() == 0) {
            self_status = "正常";
          }
          state = QueryUStatus;
        } else {
          timeout++;
        }

        break;
      }
      case QueryUStatus: {
        int leftNum = UNum;
        int index = 0;
        while (leftNum > 0) {
          int qNum = BulkNumZigbee;
          if (qNum > leftNum) {
            qNum = leftNum;
          }

          if (version.find("5.1") == 0) {
            auto resp = zc->Query(BuildReqChanAddr(), 4, 0x2000 + index * 5 * BulkNumZigbee,
                                  qNum * 5);
            if (resp != nullptr) {
              timeout = 0;
              for (int i = 0; i < qNum; i++) {
                auto tag = etags[index * BulkNumZigbee + i];
                if (tag != nullptr) {
                  tag->Update(
                      resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                      resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                      resp->GetUint16(4 + i * 5));
                }
              }
            } else {
              timeout++;
            }
          }

          leftNum -= qNum;
          index++;
        }
        state = QueryULed;

      } break;
      case QueryULed: {
        int QueryBlock = 24;
        int leftNum = UNum;
        int index = 0;
        while (leftNum > 0) {
          int qNum = QueryBlock;
          if (qNum > leftNum) {
            qNum = leftNum;
          }
          auto resp = zc->Query(BuildReqChanAddr(), 3, 0x100 + index * QueryBlock, qNum);
          if (resp != nullptr) {
            timeout = 0;
            for (int i = 0; i < qNum; i++) {
              auto tag = etags[i + index * QueryBlock];
              if (tag != nullptr) {
                tag->Update(resp->GetUint16(i) & 0xff);
              }
            }

          } else {
            timeout++;
          }
          leftNum -= qNum;
          index++;
        }

        state = CheckUChange;
        if (version.find("5.1") == 0) {
          state = QueryCabInfo;
        }

        break;
      }
      case QueryCabInfo: {
        int leftNum = UNum;
        int index = 0;
        while (leftNum > 0) {
          int qNum = BulkNumZigbee;
          if (qNum > leftNum) {
            qNum = leftNum;
          }

          auto resp =
              zc->Query(BuildReqChanAddr(), 3, 0x300 + index * 5 * BulkNumZigbee, qNum * 5);
          if (resp != nullptr) {
            timeout = 0;
            for (int i = 0; i < qNum; i++) {
              auto tag = etags[index * BulkNumZigbee + i];
              if (tag != nullptr) {
                tag->UpdateCabInfo(
                    resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                    resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                    resp->GetUint16(4 + i * 5));
              }
            }
          } else {
            timeout++;
          }

          leftNum -= qNum;
          index++;
        }
        state = QueryLedTac;
        break;
      }
      case QueryLedTac: {
        if(nullptr == channel) {
          timeout++;
        }
        auto resp = channel->Query(BuildReqChanAddr(), 0x03, 0x280, 2);
        if (resp != nullptr) {
          timeout = 0;
          string temp = resp->Dump();
          while (temp.find(' ') != -1) {
            temp.erase(temp.find(' '), 1);
          }
          led_tac = temp.substr(6, 8);
          state = CheckUChange;
          resetNum++;
        } else {
          timeout++;
        }
      } break;
    }
  } else {
    resp->GetBytes(0, buffer, 4);

    switch (buffer[1]) {
      case 0x20: {
        // buffer[0] = 0;
        // zc->Ack(addr, 0x20, buffer, 1);
        int dataLen = buffer[2];
        resp->GetBytes(3, buffer, dataLen);
        int tagBlk = 12;
        int tagNum = dataLen / tagBlk;
        timeUpdate = std::time(nullptr);
        for (int i = 0; i < tagNum; i++) {
          int tagIndex = buffer[i * tagBlk + 0] - 1;
          if (tagIndex >= 0 && tagIndex < 64) {
            uint16_t idA = ((uint16_t)buffer[i * tagBlk + 2] << 8) |
                           (buffer[i * tagBlk + 1]);
            uint16_t idB = ((uint16_t)buffer[i * tagBlk + 4] << 8) |
                           (buffer[i * tagBlk + 3]);
            uint16_t idC = ((uint16_t)buffer[i * tagBlk + 6] << 8) |
                           (buffer[i * tagBlk + 5]);
            uint16_t idD = ((uint16_t)buffer[i * tagBlk + 8] << 8) |
                           (buffer[i * tagBlk + 7]);
            if (etags[tagIndex] != nullptr) {
              etags[tagIndex]->Update(idA, idB, idC, idD,
                                      ((uint16_t)buffer[i * tagBlk + 9] << 8) |
                                          buffer[i * tagBlk + 10]);

              etags[tagIndex]->Update(buffer[i * tagBlk + 11]);
            }
          }
        }
      }

      break;
      case 0x21:  // heartbeat
      {
        // buffer[0] = 0;
        // zc->Ack(addr, 0x21, buffer, 1);
        timeEnvUpdate = std::time(nullptr);
        timeUpdate = std::time(nullptr);
        for (int i = 0; i < 12; i++) {
          auto env = resp->GetUint16(i);

          envVal[i] = env;
        }
        Invalidate(0);

        SPDLOG_DEBUG("strip heartbeat: id:[{0}:{1}] esn:[{2}]", channel->ID(),
                     addr, esn);
      }

      break;
    }
  }

  return 0;
}

void AssetStrip::QuerySelfStatus() {
  auto pc = dynamic_pointer_cast<PairChannel>(channel);
  auto resp = pc->Query(BuildReqChanAddr(), 02, 0x140, 8);
  if (resp != nullptr) {
    self_status = "";
    for (int index = 0; index < 8; index++) {
      if (resp->GetBit(index)) {
        if (self_status.size() == 0) {
          self_status += "告警";
        }
        self_status += index == 0 ? "，资产条通信异常" : "";
        self_status += index == 1 ? "，U位不匹配" : "";
        self_status += index == 2 ? "，温度异常" : "";
        self_status += index == 3 ? "，EIC异常" : "";
      }
    }
    if (self_status.size() == 0) {
      self_status = "正常";
    }
  }
}

}  // namespace biz
}  // namespace xassets
