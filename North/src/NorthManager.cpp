
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/HwAgent.h>

using namespace xassets::config;
namespace xassets {
namespace north {

NorthManager::NorthManager() {
  auto& cfg = ConfigNorth::GetInstance();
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
      hw.GetSN(sn);
      auto name = std::get<2>(cfgMqtt);
      auto kemqtt = make_shared<KEMQTT>(sn, ip, std::stoi(port), name);
      mpKEMqtt[key] = keMqtt;
    }
  }
}

NorthManager::~NorthManager() {}
NorthManager& NorthManager::GetInstance() {
  static NorthManager mng;
  return mng;
}
}  // namespace north

}  // namespace xassets