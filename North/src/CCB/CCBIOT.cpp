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
    std::this_thread::sleep_for(20ms);

    switch (state) {
      case IOTInitSDK: {
        SetCfgPath("/tmp/");

        bool cfgInvalid = true;

        std::string jsFields[] = {"version",  "security",  "unique_id",
                                  "app_id",   "device_id", "host_ip",
                                  "port_num", "tenant_id", "user",
                                  "password", "log_path",  "log_level"};
        json jsCfg;

        auto& cfgNorth = ConfigNorth::GetInstance();
        for (int i = 0; i < sizeof(jsFields) / sizeof(jsFields[0]); i++) {
          string cfgValue = cfgNorth.GetSDK(jsFields[i]);
          jsCfg[jsFields[i]] = cfgValue;
          if (cfgValue == "") {
            if (jsFields[i] == "host_ip") {
              cfgInvalid = false;
            } else if (jsFields[i] == "port_num") {
              cfgInvalid = false;
            }
          }
        }
        std::ofstream fJson("/tmp/iot-mqtt-sdk-conf.json.f5",
                            ios::out | ios::trunc);

        if (fJson.is_open()) {
          fJson << jsCfg << std::endl;

          fJson.close();
        }
        if (cfgInvalid == false) {
          SPDLOG_WARN("ccbiot [host_ip] or [port_num] empty");
          std::this_thread::sleep_for(3000ms);
          continue;
        }
        int rc = InitialSDK("f5", true, [](struct AsyncEvent event) {
          auto& mng = CCBIOT::GetInstance();
          mng.ProcessEvent(&event);
        });
        if (rc != IOT_ERR_SUCCESS) {
          SPDLOG_ERROR("ccbiot sdk init error:{0}", rc);
          std::this_thread::sleep_for(3000ms);
          continue;
        }
        SPDLOG_INFO("ccbiot [init]: success");

        state = IOTAutoRegister;
      } break;
      case IOTAutoRegister: {
        json jsReg;

        jsReg["Eqmt_Nm"] = "test_autoReg_dev_ldl1127";
        jsReg["Orig_Stm_ID"] = "test_autoReg_dev_ldl1127";
        jsReg["Eqmt_Modl"] = "XBRO";
        jsReg["Sys_TpCd"] = "01";
        jsReg["Eqmt_Seq_No"] = "test_autoReg_dev_ldl1127";
        jsReg["MAC_Addr"] = "68-EC-C5-55-74-5F";
        jsReg["Blng_InsID"] = "110763600";
        jsReg["IP_Addr"] = "192.168.5.249";

        bool rc = AutoRegisterAndAddDevice(jsReg.dump().c_str());
        if (rc) {
          SPDLOG_INFO("ccbiot [register]: success");
          state = IOTLogIn;
        }
      } break;
      case IOTLogIn: {
      } break;
      default:
        break;
    }
  }
}

void CCBIOT::ProcessEvent(struct AsyncEvent* event) {
  SPDLOG_INFO("ccbiot [event]: Id:{0},Name:{1},Time:{2},AppId:{3}",
              event->EventId, event->EventName, event->EventTime,
              event->UserAppId);

  SPDLOG_TRACE("ccbiot [event]: Data:{0}", event->EventData);
  json jsEvent;
  try {
    jsEvent = json::parse(event->EventData);
  } catch (const std::exception& e) {
    SPDLOG_WARN("ccbiot [event]: json error:{0}", e.what());
  }

  if (strcmp(event->EventName, "SubDevBindNotification") == 0) {
    if (jsEvent.contains("subDevice")) {
      json jsSubDev = jsEvent["subDevice"];

      ActiveSubDevice(jsSubDev.dump().c_str());
    }
  } else if (strcmp(event->EventName, "activeSubDevComplete") == 0) {
    auto desc = jsEvent["desc"].get<string>();
    auto hwId = jsEvent["HardwareId"].get<string>();

    if (desc == "success") {
      ReportDeviceStatus(hwId.c_str(), "ONLINE");
    }
  }

  if (jsEvent.contains("autoRegSuccess")) {
    int autoRegCode = jsEvent["autoRegSuccess"].get<int>();
    if (autoRegCode == 1) {
      SPDLOG_INFO("ccbiot [event]: register success. appId:{0},uniqueId:{1}",
                  jsEvent["appId"].get<std::string>(),
                  jsEvent["uniqueId"].get<std::string>());
    } else {
      if (jsEvent.contains("desc")) {
        SPDLOG_WARN("ccbiot [event]: register error:{0}",
                    jsEvent["desc"].get<std::string>());
      } else {
        SPDLOG_WARN("ccbiot [event]: register error!");
      }
    }
  }

  if (jsEvent.contains("loginSuccess")) {
    int autoLoginCode = jsEvent["loginSuccess"].get<int>();
    if (autoLoginCode == 1) {
      SPDLOG_INFO("ccbiot [event]: login success.");
    } else {
      if (jsEvent.contains("desc")) {
        SPDLOG_WARN("ccbiot [event]: login error:{0}",
                    jsEvent["desc"].get<std::string>());
      } else {
        SPDLOG_WARN("ccbiot [event]: login error!");
      }
    }
  }
  // auto_reg_json = cJSON_GetObjectItem(in_json, "autoRegSuccess");
  //   if (auto_reg_json != NULL) { /* login ack */
  //       if (auto_reg_json->valueint == 1) {
  //           fprintf(stderr, "%s: sdk auto register success [%s]\n",
  //           _prog_name, desc_json->valuestring); appid_json =
  //           cJSON_GetObjectItem(in_json, "appId"); uniqueid_json =
  //           cJSON_GetObjectItem(in_json, "uniqueId"); _app_id =
  //           strdup(appid_json->valuestring); _unique_id =
  //           strdup(uniqueid_json->valuestring); fprintf(stderr, "%s: sdk auto
  //           register, appid is:[%s],uniqueid is:[%s]\n", _prog_name,
  //                   appid_json->valuestring,uniqueid_json->valuestring);
  //       } else {
  //           if (desc_json != NULL)
  //               fprintf(stderr, "%s: sdk auto register error [%s]\n",
  //               _prog_name, desc_json->valuestring);
  //           else
  //               fprintf(stderr, "%s: sdk auto register error\n", _prog_name);
  //           _interrupted = true; /* exit loop */
  //           return;
  //       }
  //   }

  //   login_success_json = cJSON_GetObjectItem(in_json, "loginSuccess");

  //   if (login_success_json != NULL) { /* login ack */
  //       if (login_success_json->valueint == 1) {
  //           fprintf(stderr, "%s: sdk login success [%s]\n", _prog_name,
  //           desc_json->valuestring); _login_flag = true; _login_success =
  //           true;
  //       } else {
  //           if (desc_json != NULL)
  //               fprintf(stderr, "%s: sdk login error [%s]\n", _prog_name,
  //               desc_json->valuestring);
  //           else
  //               fprintf(stderr, "%s: sdk login error\n", _prog_name);
  //           //_interrupted = true; /* exit loop */
  //           return;
  //       }
  //   }
}

}  // namespace north
}  // namespace xassets
