
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/HwAgent.h>

#include <thread>

#include "../../Version/version.h"
#include <unistd.h>
#include <XAssets/Config/ConfigNorth.h>
#include <spdlog/spdlog.h>
using namespace xassets::config;
namespace xassets {

namespace biz {

XDUDManager::XDUDManager() : syncThread(0) {
  timeServer = "";
  autoSync = 0;
  if(0 == access("/dev/i2c-2",F_OK)){
    SetTimeSync("", false, false);
  }

  eth0Status =
      make_shared<fstream>("/sys/class/net/eth0/carrier", ios::in | ios::out);
  eth1Status =
      make_shared<fstream>("/sys/class/net/eth1/carrier", ios::in | ios::out);
  std::thread trdCheck(&XDUDManager::CheckIO, this);
  trdCheck.detach();

  auto skip = ConfigNorth::GetInstance().GetSkip();

  AddTelemetry("project_root");
  AddTelemetry("1_1_0", "软件版本", "string", "", [&]() -> shared_ptr<Metric> {
    std::string nValue = tag_name.substr(0, tag_name.find("-"));

    if (std::abs(timeInvalid - prevTime[0]) > ValuePushMax ||
        (nValue != prevTxtValue[0])) {
      if (prevTime[0] == 0) {
        prevTime[0] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[0] = timeInvalid;
      }

      prevTxtValue[0] = nValue;

      return make_shared<Metric>(nValue);
    }
    return nullptr;
  });

  AddTelemetry("1_2_0", "设备型号", "string", "", [&]() -> shared_ptr<Metric> {
#ifdef RAINBOW_C
    std::string nValue = "RB-C RJ45";
#else
    // std::string nValue = "XDUD-G3000";
    std::string nValue = "FAU-A3000-I0404-Dx";
#endif

    if (std::abs(timeInvalid - prevTime[1]) > ValuePushMax ||
        (nValue != prevTxtValue[1])) {
      if (prevTime[1] == 0) {
        prevTime[1] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[1] = timeInvalid;
      }

      prevTxtValue[1] = nValue;

      return make_shared<Metric>(nValue);
    }
    return nullptr;
  });
  AddTelemetry("1_3_0", "硬件版本", "string", "", [&]() -> shared_ptr<Metric> {

  std::string nValue = "RB-C02PRO";
#ifdef RAINBOW_C
    std::string nValue = "RB-C RJ45 V1.1";
#else
    std::string sysVersion = "Debian Kernel-V5.10.110";
    util::HwAgent::GetInstance().GetVersionInfo(nValue, sysVersion);
#endif

    if (std::abs(timeInvalid - prevTime[2]) > ValuePushMax ||
        (nValue != prevTxtValue[2])) {
      if (prevTime[2] == 0) {
        prevTime[2] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[2] = timeInvalid;
      }

      prevTxtValue[2] = nValue;

      return make_shared<Metric>(nValue);
    }
    return nullptr;
  });

  AddTelemetry("1_4_0", "操作系统", "string", "", [&]() -> shared_ptr<Metric> {
  std::string nValue = "Debian Kernel-V5.10.110";
#ifdef RAINBOW_C
    std::string nValue = "Linux-3.14.28";
#else
    std::string hwVersion = "RB-C02PRO";
    util::HwAgent::GetInstance().GetVersionInfo(hwVersion, nValue);
#endif
    if (std::abs(timeInvalid - prevTime[3]) > ValuePushMax ||
        (nValue != prevTxtValue[3])) {
      if (prevTime[3] == 0) {
        prevTime[3] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[3] = timeInvalid;
      }

      prevTxtValue[3] = nValue;

      return make_shared<Metric>(nValue);
    }
    return nullptr;
  });

  AddTelemetry("1_6_0", "序列号", "string", "", [&]() -> shared_ptr<Metric> {
    std::string nValue = "888888";
    string sn;
    auto& hw = xassets::util::HwAgent::GetInstance();
    #ifdef RAINBOW_C
      hw.GetRainbowCSN(sn);
      // sn = "99999999";   云机柜镜像部署要求使用统一的sn
    #else
      if(1== skip){
        sn = "99999999";
      }else{
        hw.GetSN(sn);
      }
    #endif

    if (std::abs(timeInvalid - prevTime[14]) > ValuePushMax ||
        (nValue != prevTxtValue[13])) {
      if (prevTime[14] == 0) {
        prevTime[14] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[14] = timeInvalid;
      }

      prevTxtValue[13] = nValue;

      return make_shared<Metric>(sn);
    }
    return nullptr;
  });

#ifndef RAINBOW_C
  AddTelemetry("1_5_0", "产品类型", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = 1;

    if (std::abs(timeInvalid - prevTime[4]) > ValuePushMax ||
        (nValue != prevValue[4])) {
      if (prevTime[4] == 0) {
        prevTime[4] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[4] = timeInvalid;
      }

      prevValue[4] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });

  AddTelemetry("2_1_0", "DI1", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[5];

    if (std::abs(timeInvalid - prevTime[5]) > ValuePushMax ||
        (nValue != prevValue[5])) {
      if (prevTime[5] == 0) {
        prevTime[5] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[5] = timeInvalid;
      }

      prevValue[5] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });
  AddTelemetry("2_2_0", "DI2", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[6];

    if (std::abs(timeInvalid - prevTime[6]) > ValuePushMax ||
        (nValue != prevValue[6])) {
      if (prevTime[6] == 0) {
        prevTime[6] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[6] = timeInvalid;
      }

      prevValue[6] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });

  AddTelemetry("2_3_0", "LAN1", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[7];

    if (std::abs(timeInvalid - prevTime[7]) > ValuePushMax ||
        (nValue != prevValue[7])) {
      if (prevTime[7] == 0) {
        prevTime[7] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[7] = timeInvalid;
      }

      prevValue[7] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });
  AddTelemetry("2_4_0", "LAN2", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[8];

    if (std::abs(timeInvalid - prevTime[8]) > ValuePushMax ||
        (nValue != prevValue[8])) {
      if (prevTime[8] == 0) {
        prevTime[8] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[8] = timeInvalid;
      }

      prevValue[8] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });
  AddTelemetry("2_5_0", "电源1", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[3];

    if (std::abs(timeInvalid - prevTime[9]) > ValuePushMax ||
        (nValue != prevValue[9])) {
      if (prevTime[9] == 0) {
        prevTime[9] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[9] = timeInvalid;
      }

      prevValue[9] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });

  AddTelemetry("2_6_0", "电源2", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[4];

    if (std::abs(timeInvalid - prevTime[10]) > ValuePushMax ||
        (nValue != prevValue[10])) {
      if (prevTime[10] == 0) {
        prevTime[10] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[10] = timeInvalid;
      }

      prevValue[10] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });

  AddTelemetry("2_7_0", "总电源", "int", "", [&]() -> shared_ptr<Metric> {
    int nValue = ioValue[0];

    if (std::abs(timeInvalid - prevTime[11]) > ValuePushMax ||
        (nValue != prevValue[11])) {
      if (prevTime[11] == 0) {
        prevTime[11] = timeInvalid + rand() % ValuePushMax;
      } else {
        prevTime[11] = timeInvalid;
      }

      prevValue[11] = nValue;

      return make_shared<Metric>(std::to_string(nValue));
    }
    return nullptr;
  });

  AddTelemetry("2_8_0", "IP Bonding状态", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (std::abs(timeInvalid - prevTime[13]) > 15) {
                   prevTime[13] = timeInvalid;
                   return make_shared<Metric>(
                       std::to_string(util::Network::GetBondStatus()));
                 }
                 return nullptr;
               });

  SetTimeSync("", false, false);
#endif
  BlingBling();
}


XDUDManager::~XDUDManager() {}
XDUDManager& XDUDManager::GetInstance() {
  static XDUDManager mng;
  return mng;
}

void XDUDManager::AddTelemetry(string parentId) {
  auto telem = std::make_shared<Telemetry>(
      parentId, cid, name, [&]() -> shared_ptr<Metric> {
        int nValue = 1;
        if (std::abs(timeInvalid - prevTime[12]) > ValuePushMax ||
            (nValue != prevValue[12])) {
          if (prevTime[12] == 0) {
            prevTime[12] = timeInvalid + rand() % ValuePushMax;
          } else {
            prevTime[12] = timeInvalid;
          }

          prevValue[12] = nValue;

          return make_shared<Metric>(nValue);
        }
        return nullptr;
      });
  telem->SetBordType("2.3.1.1.1.17.1");
  mpTelemetry[cid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void XDUDManager::AddTelemetry(string id, string name, string vtype,
                               string unit,
                               function<shared_ptr<Metric>()> getter) {
  auto tid = cid + "_" + id;
  auto telem =
      std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit, getter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void XDUDManager::AddTelemetry(string id, string name, string vtype,
                               string unit,
                               function<shared_ptr<Metric>()> getter,
                               function<int(string)> setter) {
  auto tid = cid + "_" + id;
  auto telem = std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit,
                                           getter, setter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

int XDUDManager::Invalidate(int mod) {
  auto& cfg = ConfigNorth::GetInstance();
  if(1 == cfg.GetSkip()){
    return 0;
  }

  if (mod == 0) {
    ValuePushMax = MetricManager::GetInstance().GetPushIntervalSeconds();
    timeInvalid = std::time(nullptr);
    for (auto tele : mpTelemetry) {
      if (0 == access("/dev/i2c-5", F_OK) && std::string::npos != tele.first.find("0_001_2")) {
        continue;
      }
      tele.second->Invalidate();
    }
  } else {
    for (int i = 0; i < sizeof(prevTime) / sizeof(prevTime[0]); i++) {
      prevTime[i] = 0;
    }
  }
  return 0;
}

void XDUDManager::BlingBling(){
  auto& cfg = ConfigNorth::GetInstance();
  if(1 == cfg.GetSkip()){
    for (auto tele : mpTelemetry) {
      MetricManager::GetInstance().DelTelemetry(tele.second);
    }
  }else{
    for (auto tele : mpTelemetry) {
      if (0 == access("/dev/i2c-5", F_OK) && std::string::npos != tele.first.find("0_001_2")) {
        MetricManager::GetInstance().DelTelemetry(tele.second);
        continue;
      }
      MetricManager::GetInstance().AddTelemetry(tele.second);
    }
  }
}


void XDUDManager::CheckIO() {
  auto& cfgGpio = ConfigGpio::GetInstance();
  int sCnt = 0;
  for (;;) {
    std::this_thread::sleep_for(500ms);
    sCnt++;

    ioValue[3] = cfgGpio.IN("PWR-DET1");
    if (ioValue[3] == 0) {
      ioValue[1] = 0;
    }
    ioValue[4] = cfgGpio.IN("PWR-DET2");
    if (ioValue[4] == 0) {
      ioValue[2] = 0;
    }

    if ((ioValue[1] | ioValue[2]) == 0) {
      if (ioValue[3]) {
        ioValue[0] = 1;
      } else if (ioValue[4]) {
        ioValue[0] = 2;
      } else {
        ioValue[0] = 0;
      }
    } else {
      if ((ioValue[3] & ioValue[4]) == 0) {
        ioValue[0] = 0;
      } else {
        ioValue[0] = 1;
      }
    }
    ioValue[5] = cfgGpio.IN("DI1");
    ioValue[6] = cfgGpio.IN("DI2");

    if (eth0Status != nullptr && eth0Status->is_open()) {
      eth0Status->seekp(0);
      char buffer[2];
      eth0Status->read(buffer, 2);
      ioValue[7] = buffer[0] - '0';
    }

    if (eth1Status != nullptr && eth1Status->is_open()) {
      eth1Status->seekp(0);
      char buffer[2];
      eth1Status->read(buffer, 2);
      ioValue[8] = buffer[0] - '0';
    }

    if (sCnt == 10) {
      sCnt = 0;
    }
    Invalidate(0);
  }
}

void XDUDManager::SetTimeSync(const string& ip, bool autosync, bool nowsync) {
  std::unique_lock<std::mutex> timeLock(timeSyncMutex);
  ConfigGlobal& confGbl = ConfigGlobal::GetInstance();
  string ntpFilePath = confGbl.CurrentDir() + "/config/ntp.yaml";
  confGbl.PeelFile("ntp.yaml");
  auto nodeYml = YAML::LoadFile(ntpFilePath);
  if (ip.size() > 0) {
    nodeYml["time_server"] = ip;
    nodeYml["auto_update"] = autosync ? 1 : 0;

    if (nowsync) {
      string strCmd = "/usr/bin/ntpdate -b " + ip + " && hwclock -uw";
      string strRet = util::Exec::Run(strCmd);
      if (strRet.find("no server") == string::npos) {
        nodeYml["update_status"] = 1;
      } else {
        nodeYml["update_status"] = 0;
      }
      nodeYml["last_update_time"] = util::CTime::GetSystemTime();
    }
    if (!Config::SaveYamlFile(ntpFilePath, nodeYml)) {
      SPDLOG_ERROR("failed to save {}", ntpFilePath);
    }
    timeServer = ip;
    autoSync = autosync;
  } else {
    auto itm1 = nodeYml["time_server"];
    if (itm1.IsDefined() && !itm1.IsNull()) {
      timeServer = itm1.as<std::string>();
    }
    auto itm2 = nodeYml["auto_update"];
    if (itm2.IsDefined() && !itm2.IsNull()) {
      autoSync = itm2.as<int>();
    }
  }

  if (autoSync && timeServer.size() > 0 && 0 == syncThread) {  // start thread sync time
    std::thread trdSync(&XDUDManager::TimeSync, this);
    syncThread = trdSync.native_handle();
    trdSync.detach();
  }
}

void XDUDManager::TimeSync() {
  std::this_thread::sleep_for(std::chrono::seconds(2));
  string filePath =
      ConfigGlobal::GetInstance().CurrentDir() + "/config/ntp.yaml";
  for (;;) {
    std::this_thread::sleep_for(std::chrono::hours(1));
    string server;
    {
      std::unique_lock<std::mutex> timeLock(timeSyncMutex);
      if (!autoSync) {
        break;
      }
      server = timeServer;
    }
    string strCmd = "/usr/bin/ntpdate -b " + server + " && hwclock -uw";
    string strRet = util::Exec::Run(strCmd);

    std::unique_lock<std::mutex> timeLock(timeSyncMutex);
    ConfigGlobal::GetInstance().PeelFile("ntp.yaml");
    auto ntpYml = YAML::LoadFile(filePath);
    if (strRet.find("step time server") == string::npos) {
      ntpYml["update_status"] = 0;
    } else {
      ntpYml["update_status"] = 1;
    }
    ntpYml["last_update_time"] = util::CTime::GetSystemTime();
    if (!Config::SaveYamlFile(filePath, ntpYml)) {
      SPDLOG_ERROR("failed to save {}", filePath);
    }
  }
  {
    std::unique_lock<std::mutex> timeLock(timeSyncMutex);
    syncThread = 0;
  }
}
}  // namespace biz
}  // namespace xassets
