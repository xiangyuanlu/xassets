#include <XAssets/Config/ConfigCcbIot.h>
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/North/CCB/CCBIOT.h>
#include <locale.h>

#include <chrono>
#include <fstream>
#include <string>

#include "cJSON.h"

static int _login_flag = 0;
static int _login_success = 0;
static int isBinded = 0;

using namespace std::chrono_literals;
using namespace xassets::config;
namespace xassets {
namespace north {

CCBIOT::CCBIOT() { setlocale(LC_ALL, "en_US.utf8"); }
CCBIOT::~CCBIOT() {}
CCBIOT& CCBIOT::GetInstance() {
  static CCBIOT mng;
  return mng;
}

void _on_resp_message(struct AsyncEvent event) {
  cJSON* in_json;
  cJSON* login_success_json;
  cJSON* desc_json;
  cJSON* bind_success_json;

  SPDLOG_TRACE(
      "ccb_iot on rsp  EventId:{}  EventName:{}  EventTime:{}  "
      "EventData:{}  UserAppId:{}",
      event.EventId, event.EventName, event.EventTime, event.EventData,
      event.UserAppId);

  in_json = cJSON_Parse(event.EventData);
  if (in_json == NULL) {
    SPDLOG_ERROR("ccb_iot invalid sdk msg EventData:{}", event.EventData);
    return;
  }

  login_success_json = cJSON_GetObjectItem(in_json, "loginSuccess");

  desc_json = cJSON_GetObjectItem(in_json, "desc");

  if (login_success_json != NULL) { /* login ack */
    if (login_success_json->valueint == 1) {
      SPDLOG_INFO("ccb_iot login success:{}", login_success_json->valueint);
      _login_flag = 1;
      _login_success = 1;
    } else {
      if (desc_json != NULL)
        SPDLOG_ERROR("ccb_iot login error:{}", desc_json->valueint);
      else
        SPDLOG_ERROR("ccb_iot login error ");
      return;
    }
  }

  bind_success_json = cJSON_GetObjectItem(in_json, "isBinded");

  isBinded = (int)cJSON_IsTrue(bind_success_json) ? 1 : 0;

  if (strcmp(event.EventName, "AppDevUpgradeTask") == 0) {
    //  To Do DeviceUpgrade
    cJSON* request = cJSON_CreateObject();
    cJSON_AddStringToObject(request, "alternateId", event.EventId);
    cJSON_AddStringToObject(
        request, "hardwareId",
        cJSON_GetObjectItem(in_json, "hardwareId")->valuestring);
    cJSON_AddNumberToObject(request, "taskId",
                            cJSON_GetObjectItem(in_json, "taskId")->valueint);
    cJSON_AddStringToObject(request, "taskStatus", "1");
    cJSON_AddStringToObject(
        request, "taskType",
        cJSON_GetObjectItem(in_json, "taskId")->valuestring);
    char* tmp = cJSON_Print(request);
    SPDLOG_ERROR("ccb_iot DeliverUpdateTaskAck request:{}", tmp);
    SendUpgradeState(tmp);
    free(tmp);
    cJSON_Delete(request);
  }

  cJSON_Delete(in_json);
  return;
}

void CCBIOT::SDKLoop() {
  while (GetRunning()) {
    std::this_thread::sleep_for(20ms);

    switch (state) {
      case IOTInitSDK: {
        int ret =
            InitialSDK(env_plat.c_str(), XUTILS_ENCRYPT_MODE, _on_resp_message);
        state = IOTAutoRegister;
        SPDLOG_TRACE("ccb_iot_sdk init ret {}", ret);
        if (0 != ret) {
          SPDLOG_ERROR("ccb_iot_sdk init failed: {}", ret);
          return;
        }
        const char* cv = CurrentVersion();
        SPDLOG_INFO("ccb_iot_sdk verion: {}", cv);
      } break;
      case IOTAutoRegister: {
        struct IoTDeviceLogin login_req;
        memset(&login_req, 0, sizeof(IoTDeviceLogin));
        int max_len = 64 - 1;
        strncpy(login_req.appId, app_id.c_str(), app_id.length());
        strncpy(login_req.uniqueId, unique_id.c_str(), unique_id.length());
        Login(login_req);
        std::this_thread::sleep_for(1000ms);
        SPDLOG_ERROR(
            "ccb_iot_sdk init login_flag:{}  login_success:{}  isBind:{}",
            _login_flag, _login_success, isBinded);
        while (!_login_flag) {
          SPDLOG_TRACE("ccb_iot_sdk init _login_flag is false");
          std::this_thread::sleep_for(1000ms);
        }

        if (!isBinded) {
          BindDevice("{ \"modules\": \"\" }");
        }

        state = IOTLogIn;
      } break;
      case IOTLogIn: {
        std::this_thread::sleep_for(1000ms);
      } break;
      default:
        break;
    }
  }
  return;
}

void CCBIOT::SendLoop() {
  mq = MetricManager::GetInstance().AddMetricQueue();
  if (mq == nullptr) {
    SPDLOG_ERROR("ccb_iot_sdk mq get error");
    return;
  }
  auto& cfgCcbModel = ConfigCcbIot::GetInstance();
  while (GetRunning()) {
    if (!_login_success) {
      std::this_thread::sleep_for(1000ms);
      continue;
    }
    // while (true) {
    std::this_thread::sleep_for(5ms);
    auto metrics = mq->GetMetrics();
    if (metrics.empty()) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    cJSON* request = cJSON_CreateObject();
    cJSON_AddStringToObject(request, "cmdName", "dummyname");
    cJSON* arr = cJSON_CreateObject();
    //  auto ip = std::get<0>(cfgMqtt);
    for (auto m : metrics) {
      auto dspt = m->Description();
      cJSON* met = cJSON_CreateObject();
      auto mc = cfgCcbModel.GetModel(std::get<1>(dspt)).c_str();
      cJSON_AddStringToObject(met, "metric", mc);
      cJSON_AddStringToObject(met, "id", (std::get<0>(dspt)).c_str());
      cJSON_AddStringToObject(met, "state", std::to_string(m->State()).c_str());
      cJSON_AddStringToObject(met, "value", m->ValueTxt().c_str());
      cJSON_AddStringToObject(met, "time", std::to_string(m->Time()).c_str());
      cJSON_AddItemToArray(arr, met);
      SPDLOG_TRACE("ccb_iot_sdk m:{} id:{} st:{} v:{}", mc, std::get<0>(dspt),
                   m->State(), m->ValueTxt());
    }

    cJSON_AddItemToObject(request, "Data", arr);
    char* tmp = cJSON_Print(request);
    SendMeasureMessage(tmp);
    SPDLOG_INFO("ccb_iot_sdk send to iot len:{}  msg:{}", strlen(tmp), tmp);
  }
}

bool CCBIOT::GetRunning() {
  std::unique_lock<mutex> lk(mtxRun);
  return isRunning;
}
void CCBIOT::SetRunning(bool r) {
  std::unique_lock<mutex> lk(mtxRun);
  isRunning = r;
}

void CCBIOT::Start(const string& a_id, const string& u_id, const string& e_p) {
  SPDLOG_INFO("north ccbiot param app_id:{} unique_id:{} env_plat:{}", a_id,
              u_id, e_p);
  if (a_id.empty() || u_id.empty() || e_p.empty()) {
    SPDLOG_ERROR(
        "ccbiot param illegal, start failed! app_id:{} unique_id:{} plat:{}",
        a_id, u_id, e_p);
    return;
  }
  app_id = a_id;
  unique_id = u_id;
  env_plat = e_p;

  if (GetRunning()) {
    SPDLOG_ERROR("ccbiot already running, start failed");
    return;
  }
  state = IOTInitSDK;
  SetRunning(true);
  threadSDK = std::thread(&CCBIOT::SDKLoop, this);
  threadSend = std::thread(&CCBIOT::SendLoop, this);
}

void CCBIOT::Stop() {
  SetRunning(false);
  std::this_thread::sleep_for(1000ms);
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
  //           strdup(uniqueid_json->valuestring); fprintf(stderr, "%s: sdk
  //           auto register, appid is:[%s],uniqueid is:[%s]\n", _prog_name,
  //                   appid_json->valuestring,uniqueid_json->valuestring);
  //       } else {
  //           if (desc_json != NULL)
  //               fprintf(stderr, "%s: sdk auto register error [%s]\n",
  //               _prog_name, desc_json->valuestring);
  //           else
  //               fprintf(stderr, "%s: sdk auto register error\n",
  //               _prog_name);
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

// void CCBIOT::SDKLoop() {
//   while (isRunning) {
//     std::this_thread::sleep_for(20ms);

//     switch (state) {
//       case IOTInitSDK: {
//         SetCfgPath("/tmp/");

//         bool cfgInvalid = true;

//         std::string jsFields[] = {"version",  "security",  "unique_id",
//                                   "app_id",   "device_id", "host_ip",
//                                   "port_num", "tenant_id", "user",
//                                   "password", "log_path",  "log_level"};
//         json jsCfg;

//         auto& cfgNorth = ConfigNorth::GetInstance();
//         for (int i = 0; i < sizeof(jsFields) / sizeof(jsFields[0]); i++) {
//           string cfgValue = cfgNorth.GetSDK(jsFields[i]);
//           jsCfg[jsFields[i]] = cfgValue;
//           if (cfgValue == "") {
//             if (jsFields[i] == "host_ip") {
//               cfgInvalid = false;
//             } else if (jsFields[i] == "port_num") {
//               cfgInvalid = false;
//             }
//           }
//         }
//         std::ofstream fJson("/tmp/iot-mqtt-sdk-conf.json.f5",
//                             ios::out | ios::trunc);

//         if (fJson.is_open()) {
//           fJson << jsCfg << std::endl;

//           fJson.close();
//         }
//         if (cfgInvalid == false) {
//           SPDLOG_WARN("ccbiot [host_ip] or [port_num] empty");
//           std::this_thread::sleep_for(3000ms);
//           continue;
//         }
//         int rc = InitialSDK("f5", true, [](struct AsyncEvent event) {
//           auto& mng = CCBIOT::GetInstance();
//           mng.ProcessEvent(&event);
//         });
//         if (rc != IOT_ERR_SUCCESS) {
//           SPDLOG_ERROR("ccbiot sdk init error:{0}", rc);
//           std::this_thread::sleep_for(3000ms);
//           continue;
//         }
//         SPDLOG_INFO("ccbiot [init]: success");

//         state = IOTAutoRegister;
//       } break;
//       case IOTAutoRegister: {
//         json jsReg;

//         jsReg["Eqmt_Nm"] = "test_autoReg_dev_ldl1127";
//         jsReg["Orig_Stm_ID"] = "test_autoReg_dev_ldl1127";
//         jsReg["Eqmt_Modl"] = "XBRO";
//         jsReg["Sys_TpCd"] = "01";
//         jsReg["Eqmt_Seq_No"] = "test_autoReg_dev_ldl1127";
//         jsReg["MAC_Addr"] = "68-EC-C5-55-74-5F";
//         jsReg["Blng_InsID"] = "110763600";
//         jsReg["IP_Addr"] = "192.168.5.249";

//         bool rc = AutoRegisterAndAddDevice(jsReg.dump().c_str());
//         if (rc) {
//           SPDLOG_INFO("ccbiot [register]: success");
//           state = IOTLogIn;
//         }
//       } break;
//       case IOTLogIn: {
//       } break;
//       default:
//         break;
//     }
//   }
// }

}  // namespace north
}  // namespace xassets
