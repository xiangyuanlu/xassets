#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/North/CCB/CCBIOT.h>
#include <locale.h>

#include <chrono>
#include <fstream>

using namespace std::chrono_literals;
using namespace xassets::config;
namespace xassets {
namespace north {

CCBIOT::CCBIOT() {
  setlocale(LC_ALL, "en_US.utf8");
  isRunning = true;
  threadSDK = std::thread(&CCBIOT::SDKLoop, this);
}
CCBIOT::~CCBIOT() {}
CCBIOT& CCBIOT::GetInstance() {
  static CCBIOT mng;
  return mng;
}

void CCBIOT::SDKLoop() {
  while (isRunning) {
    SetCfgPath("/tmp/");

    // {
    //     "version": "0.0.1.0",
    //     "security": "false",
    //     "unique_id": "c-sdk-test-autoReg-ldl-0930",
    //     "app_id": "6454caf0750849e18e9e099ca1707659",
    //     "device_id": "5AF2DD353653371AAAAE8030A57AFF73",
    //     "host_ip": "128.196.200.81",
    //     "port_num": "1883",
    //     "tenant_id": "iot_pro_test",
    //     "user": "iot_c",
    //     "password": "0b7a872034d0b7c6070b7e1109e2b570",
    //     "log_path": "./iot-mqtt-sdk.log",
    //     "log_level": "debug"
    // }

    std::string jsFields[] = {"version",  "security",  "unique_id",
                              "app_id",   "device_id", "host_ip",
                              "port_num", "tenant_id", "user",
                              "password", "log_path",  "log_level"};
    json jsCfg;

    auto& cfgNorth = ConfigNorth::GetInstance();
    for (int i = 0; i < sizeof(jsFields) / sizeof(jsFields[0]); i++) {
      jsCfg[jsFields[i]] = cfgNorth.GetSDK(jsFields[i]);
    }
    std::ofstream fJson("/tmp/iot-mqtt-sdk-conf.json.f5",
                        ios::out | ios::trunc);

    if (fJson.is_open()) {
      fJson << jsCfg << std::endl;

      fJson.close();
    }
    if (InitialSDK("f5", true, [](struct AsyncEvent event) {
          auto& mng = CCBIOT::GetInstance();
          mng.ProcessEvent(&event);
        }) != IOT_ERR_SUCCESS) {
      SPDLOG_ERROR("init ccb sdk error");
      std::this_thread::sleep_for(3000ms);
      continue;
    }

    for (;;) {
      std::this_thread::sleep_for(20ms);
    }
  }
}

void CCBIOT::ProcessEvent(struct AsyncEvent* event) {}

}  // namespace north
}  // namespace xassets
