#pragma once

#include <spdlog/spdlog.h>

#include <cinatra/nlohmann_json.hpp>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
using json = nlohmann::json;

#include <XAssets/Biz/Monitor/MetricManager.h>

#include "iot-mqtt-sdk.h"
using namespace xassets::biz;

namespace xassets {
namespace north {

enum IOTState {
  IOTInitSDK = 0,
  IOTAutoRegister,
  IOTLogIn,
};
class CCBIOT {
 public:
  static CCBIOT& GetInstance();
  void UpdatePoint(std::string ip, int port);

  void Start(const string& a_id, const string& u_id, const string& e_p);
  void Stop();
  bool GetRunning();
  void SetRunning(bool r);

 private:
  bool isRunning = false;
  std::thread threadSDK;
  IOTState state = IOTInitSDK;
  void SDKLoop();
  void ProcessEvent(struct AsyncEvent* event);

  void initSdk();
  std::thread threadSend;
  void SendLoop();
  shared_ptr<MetricQueue> mq;

  std::mutex mtxRun;

  string app_id = "iot_bcc1234567890";
  string unique_id = "ztest";
  string env_plat = "f5";

 private:
  CCBIOT();
  ~CCBIOT();
  CCBIOT(const CCBIOT&) = delete;
  CCBIOT& operator=(const CCBIOT&) = delete;
};

}  // namespace north
}  // namespace xassets
