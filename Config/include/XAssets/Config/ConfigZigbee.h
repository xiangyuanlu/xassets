#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigZigbee : public Config {
 public:
  static ConfigZigbee& GetInstance();

 public:
  string GetDevName();
  string GetDevPwd();
  int GetZigbeeMode();
  int GetZigbeeChannel();
  int GetZigbeePanID();
  int GetZigbeeAddr();
  int GetPowerLevel();
  int GetTryNum();
  int GetTryInterval();
  int GetSerialRate();

 private:
  ConfigZigbee();
  ~ConfigZigbee();
  ConfigZigbee(const ConfigZigbee&) = delete;
  ConfigZigbee& operator=(const ConfigZigbee&) = delete;
};
}  // namespace config
}  // namespace xassets