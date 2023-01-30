
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Util/Time.h>

#include <thread>

#include "../../Version/version.h"

using namespace xassets::config;
namespace xassets {

namespace biz {

XDUDManager::XDUDManager() : syncThread(-1) {
  timeServer = "";
  autoSync = 0;
  eth0Status =
      make_shared<fstream>("/sys/class/net/eth0/carrier", ios::in | ios::out);
  eth1Status =
      make_shared<fstream>("/sys/class/net/eth1/carrier", ios::in | ios::out);
  std::thread trdCheck(&XDUDManager::CheckIO, this);
  trdCheck.detach();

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
    std::string nValue = "RB-C RJ45";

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
    std::string nValue = "RB-C RJ45 V1.1";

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
    std::string nValue = "Linux-3.14.28";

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
  telem->SetBordType("2.3.1.1.1.18.1");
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
  if (mod == 0) {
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
    std::ofstream fout(ntpFilePath);
    fout << nodeYml;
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

  if (autoSync && timeServer.size() > 0 &&
      syncThread < 0) {  // start thread sync time
    std::thread trdSync(&XDUDManager::TimeSync, this);
    syncThread = trdSync.native_handle();
    trdSync.detach();
  }
}

void XDUDManager::TimeSync() {
  std::chrono::seconds(2);
  string filePath =
      ConfigGlobal::GetInstance().CurrentDir() + "/config/ntp.yaml";
  while (autoSync) {
    std::chrono::seconds(3600);  // 1h sync time
    string strCmd = "/usr/bin/ntpdate -b " + timeServer + " && hwclock -uw";
    string strRet = util::Exec::Run(strCmd);

    auto ntpYml = YAML::LoadFile(filePath);
    if (strRet.find("step time server") == string::npos) {
      ntpYml["update_status"] = 0;
    } else {
      ntpYml["update_status"] = 1;
    }
    ntpYml["last_update_time"] = util::CTime::GetSystemTime();
    std::ofstream fo(filePath);
    fo << ntpYml;
  }
  syncThread = -1;
}
}  // namespace biz
}  // namespace xassets