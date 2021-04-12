#pragma once

#include <spdlog/spdlog.h>

#include <cinatra/nlohmann_json.hpp>
#include <functional>
#include <string>
#include <thread>

using json = nlohmann::json;

#include "iot-mqtt-sdk.h"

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

 private:
  bool isRunning = false;
  std::thread threadSDK;
  IOTState state = IOTInitSDK;
  void SDKLoop();
  void ProcessEvent(struct AsyncEvent* event);

 private:
  CCBIOT();
  ~CCBIOT();
  CCBIOT(const CCBIOT&) = delete;
  CCBIOT& operator=(const CCBIOT&) = delete;
};

}  // namespace north
}  // namespace xassets
