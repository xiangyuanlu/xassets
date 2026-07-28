
#include <XAssets/Config/ConfigNorth.h>
// #include <XAssets/North/CCB/CCBIOT.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/HwAgent.h>
#include <unistd.h>
#include <spdlog/spdlog.h>
#include <XAssets/Biz/XDUDManager.h>

#include <algorithm>

using namespace xassets::config;
namespace xassets {
namespace north {

NorthManager::NorthManager() {
  mosqpp::lib_init();

  auto& cfg = ConfigNorth::GetInstance();
  auto protocol = cfg.GetLastSetPro();
  auto policy = cfg.GetMqttPolicy();
  std::uint8_t northMask = 0;
  for (int i = 0; i < cfg.GetMqttNum() && i < 3; ++i) {
    auto mqtt = cfg.GetMqtt(i);
    if (!mqtt.ip.empty() && !mqtt.port.empty() && !mqtt.name.empty()) {
      northMask |= static_cast<std::uint8_t>(1U << i);
    }
  }
  xassets::biz::MetricManager::GetInstance().ConfigureMqttPolicy(
      policy.breakPoint, policy.continueTime, policy.pushUnchanged,
      policy.pushInterval, northMask);

  // if (0 ==  access("/dev/i2c-5", F_OK)){
  //   std::string sn = "99999999";
  //   std::string ip = "127.0.0.1";
  //   std::string port = "6700";
  //   std::string name = "资产管理";

  //   string key = ip + ":" + port;
  //   cfg.SetMqtt(ip, std::stoi(port), name, 1);
  //   auto kemqtt = make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
  //   mpKEMqtt[key] = kemqtt;
  // }else
  {
  if (1 == protocol || 4 == protocol) {
    auto num = cfg.GetMqttNum();
    for (int i = 0; i < num; i++) {
      AddNorth(i, protocol);
    }
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }

}
}

NorthManager::~NorthManager() {
  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    mpKEMqtt.clear();
  }
  mosqpp::lib_cleanup();
}
NorthManager& NorthManager::GetInstance() {
  static NorthManager mng;
  return mng;
}

bool NorthManager::AddNorth(int index, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  auto cfgMqtt = cfg.GetMqtt(index);
  auto ip = cfgMqtt.ip;
  auto port = cfgMqtt.port;
  auto name = cfgMqtt.name;
  if (ip.empty() || port.empty() || name.empty()) {
    return false;
  }

  string key = ip + ":" + port;
  std::lock_guard<std::mutex> lock(mtxKEMqtt);
  if (mpKEMqtt.count(key) > 0) {
    return false;
  }

  string sn;
  if ((access("/dev/i2c-5", F_OK) == 0) && ("127.0.0.1" == ip) &&
      (protocol == 1 || protocol == 4)) {
    sn = "99999999";
    cfg.SetSkip(1);
  } else {
    auto& hw = xassets::util::HwAgent::GetInstance();
#ifdef RAINBOW_C
    hw.GetRainbowCSN(sn);
#else
    hw.GetSN(sn);
#endif
  }
  if (sn.empty()) {
    sn = "88888888";
  }

  auto policy = cfg.GetMqttPolicy();
  mpKEMqtt[key] = make_shared<KEMQTT>(
      sn + "@xassets", ip, std::stoi(port), name, policy.keepAlive,
      static_cast<std::uint8_t>(1U << index));
  return true;
}

void NorthManager::UpdateNorth(const string& key, int inedx, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  cfg.SetSkip(0);

  if (1 == protocol || 4 == protocol) {
    XDUDManager::GetInstance().BlingBling();
    RefreshNorth();
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // ccbIOT.Stop();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }
}

std::string NorthManager::GetStatus(const string& key) {
  shared_ptr<KEMQTT> client;
  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    auto it = mpKEMqtt.find(key);
    if (it == mpKEMqtt.end()) {
      return "NOT_FOUND";
    }
    client = it->second;
  }
  return client == nullptr ? "NOT_FOUND" : client->GetStatus();
}

void NorthManager::RefreshNorth() {
  auto refreshFun = [this]() {
    std::lock_guard<std::mutex> refreshLock(mtxRefresh);
    std::this_thread::sleep_for(std::chrono::seconds(2));
    auto& north = ConfigNorth::GetInstance();
    int protocol = north.GetLastSetPro();
    switch (protocol) {
      case 1:  // Mqtt
      case 4: {
        std::uint8_t northMask = 0;
        int count = std::min(north.GetMqttNum(), 3);
        for (int i = 0; i < count; ++i) {
          auto mqtt = north.GetMqtt(i);
          if (!mqtt.ip.empty() && !mqtt.port.empty() && !mqtt.name.empty()) {
            northMask |= static_cast<std::uint8_t>(1U << i);
          }
        }

        auto policy = north.GetMqttPolicy();
        xassets::biz::MetricManager::GetInstance().ConfigureMqttPolicy(
            policy.breakPoint, policy.continueTime,
            policy.pushUnchanged, policy.pushInterval, northMask);

        map<string, shared_ptr<KEMQTT>> oldClients;
        {
          std::lock_guard<std::mutex> lock(mtxKEMqtt);
          oldClients.swap(mpKEMqtt);
        }
        oldClients.clear();
        for (int i = 0; i < count; ++i) {
          AddNorth(i, protocol);
        }
        break;
      }
      case 2:  // Http
      case 3:  // SDK
      default:
        break;
    }
  };
  std::thread refreshThread(refreshFun);
  refreshThread.detach();
}
}  // namespace north

}  // namespace xassets
