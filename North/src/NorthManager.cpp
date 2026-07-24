
#include <XAssets/Config/ConfigNorth.h>
// #include <XAssets/North/CCB/CCBIOT.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/HwAgent.h>
#include <unistd.h>
#include <spdlog/spdlog.h>
#include <XAssets/Biz/XDUDManager.h>

using namespace xassets::config;
namespace xassets {
namespace north {

NorthManager::NorthManager() {
  mosqpp::lib_init();

  auto& cfg = ConfigNorth::GetInstance();
  auto protocol = cfg.GetLastSetPro();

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
  auto ip = std::get<0>(cfgMqtt);
  auto port = std::get<1>(cfgMqtt);
  auto name = std::get<2>(cfgMqtt);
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

  mpKEMqtt[key] =
      make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
  return true;
}

void NorthManager::UpdateNorth(const string& key, int inedx, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  cfg.SetSkip(0);

  if (1 == protocol || 4 == protocol) {
    shared_ptr<KEMQTT> oldClient;
    {
      std::lock_guard<std::mutex> lock(mtxKEMqtt);
      auto kemqtt = mpKEMqtt.find(key);
      if (kemqtt != mpKEMqtt.end()) {
        oldClient = std::move(kemqtt->second);
        mpKEMqtt.erase(kemqtt);
      }
    }
    oldClient.reset();

    auto num = cfg.GetMqttNum();
    if (inedx >= num) {
      return;
    }
    XDUDManager::GetInstance().BlingBling();
    AddNorth(inedx, protocol);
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
  auto refreshFun =[=](){
    std::this_thread::sleep_for(std::chrono::seconds(2));
    ConfigNorth& north = ConfigNorth::GetInstance();
    int p_no = north.GetLastSetPro();
    switch (p_no) {
      case 1:  // Mqtt
      case 4: {
        int count = north.GetMqttNum();
        for (int i = 0; i < count; i++) {
          auto mqtt = north.GetMqtt(i);
          std::string ip = std::get<0>(mqtt);
          std::string port = std::get<1>(mqtt);
          std::string name = std::get<2>(mqtt);
          std::string id = std::get<3>(mqtt);
          string key = ip + ":" + port;
          UpdateNorth(key, i, p_no);
        }

        break;
      }
      case 2:  // Http
      case 3:  // SDK
      default:
        break;
    }
  };
  std::thread tThread(refreshFun);
  tThread.detach();
}
}  // namespace north

}  // namespace xassets
