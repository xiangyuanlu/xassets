
#include <XAssets/Config/ConfigNorth.h>
// #include <XAssets/North/CCB/CCBIOT.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/HwAgent.h>
#include <unistd.h>

using namespace xassets::config;
namespace xassets {
namespace north {

NorthManager::NorthManager() {

  auto& cfg = ConfigNorth::GetInstance();
  auto protocol = cfg.GetLastSetPro();

  if ((0 ==  access("/dev/i2c-5", F_OK)) && ("inside" == cfg.GetConfigMode())){
    std::string sn = "99999999";
    std::string ip = "127.0.0.1";
    std::string port = "6700";
    std::string name = "资产管理";

    string key = ip + ":" + port;
    cfg.SetMqtt(ip, std::stoi(port), name, 1);
    auto kemqtt = make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
    mpKEMqtt[key] = kemqtt;
  }else{

  if (1 == protocol || 4 == protocol) {
    auto num = cfg.GetMqttNum();
    for (int i = 0; i < num; i++) {
      auto cfgMqtt = cfg.GetMqtt(i);

      auto ip = std::get<0>(cfgMqtt);
      if (ip.empty()) continue;

      auto port = std::get<1>(cfgMqtt);
      if (port.empty()) continue;

      string key = ip + ":" + port;
      if (mpKEMqtt.count(key) <= 0) {
        string sn;
        auto& hw = xassets::util::HwAgent::GetInstance();
#ifdef RAINBOW_C
        hw.GetRainbowCSN(sn);
        // sn = "99999999";   云机柜镜像部署要求使用统一的sn
#else
        hw.GetSN(sn);
#endif

        auto name = std::get<2>(cfgMqtt);
        if (sn.empty()) {
          sn = "88888888";
        }
        auto kemqtt =
            make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
        mpKEMqtt[key] = kemqtt;
      }
    }
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }

}
}

NorthManager::~NorthManager() {}
NorthManager& NorthManager::GetInstance() {
  static NorthManager mng;
  return mng;
}
void NorthManager::UpdateNorth(const string& key, int inedx, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();

  if (1 == protocol || 4 == protocol) {
    auto kemqtt = mpKEMqtt.find(key);
    if (kemqtt != mpKEMqtt.end()) {
      kemqtt->second = nullptr;
      mpKEMqtt.erase(kemqtt);
    }

    auto num = cfg.GetMqttNum();
    if (inedx >= num) {
      return;
    }
    auto cfgMqtt = cfg.GetMqtt(inedx);

    auto ip = std::get<0>(cfgMqtt);
    if (ip.empty()) return;

    auto port = std::get<1>(cfgMqtt);
    if (port.empty()) return;

    auto name = std::get<2>(cfgMqtt);
    if (name.empty()) return;

    string sn;
    auto& hw = xassets::util::HwAgent::GetInstance();
#ifdef RAINBOW_C
    hw.GetRainbowCSN(sn);
#else
    hw.GetSN(sn);
#endif

    string newKey = ip + ":" + port;
    if (mpKEMqtt.count(newKey) <= 0) {
      auto kemqtt =
          make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
      mpKEMqtt[newKey] = kemqtt;
    }
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // ccbIOT.Stop();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }
}

void NorthManager::RefreshNorth() {
  if ((0 ==  access("/dev/i2c-5", F_OK)) ){
    if ("inside" == ConfigNorth::GetInstance().GetConfigMode()){
      std::string sn = "99999999";
      std::string ip = "127.0.0.1";
      std::string port = "6700";
      std::string name = "资产管理";

      string key = ip + ":" + port;
      ConfigNorth::GetInstance().SetMqtt(ip, std::stoi(port), name, 1);
      auto kemqtt = make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
      mpKEMqtt[key] = kemqtt;
      return;
    }
    if ("outside" == ConfigNorth::GetInstance().GetConfigMode()){
      std::string ip = "127.0.0.1";
      std::string port = "6700";
      string key = ip + ":" + port;
      auto kemqtt = mpKEMqtt.find(key);
      if (kemqtt != mpKEMqtt.end()) {
        kemqtt->second = nullptr;
        mpKEMqtt.erase(kemqtt);
      }
      ConfigNorth::GetInstance().SetHttp("dummy","dummy");
      return;
    }
  }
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