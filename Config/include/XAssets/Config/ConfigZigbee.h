#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigZigbee : public Config {
 public:
  static ConfigZigbee& GetInstance();

 public:
  string GetDevName(const string& portName);
  string GetDevPwd(const string& portName);
  int GetZigbeeMode(const string& portName);
  int GetZigbeeChannel(const string& portName);
  int GetZigbeePanID(const string& portName);
  int GetZigbeeAddr(const string& portName);
  int GetPowerLevel(const string& portName);
  int GetTryNum(const string& portName);
  int GetTryInterval(const string& portName);
  int GetSerialRate(const string& portName);

  int GetRemotePower(const string& portName);
  int GetRemoteHeartbeat(const string& portName);
  int GetRemoteTryNum(const string& portName);
  int GetRemoteCollectCycle(const string& portName);
  int GetRemoteTempThres(const string& portName);
  int GetRemoteHumiThres(const string& portName);
  int GetRemoteInsMod(const string& portName);

 private:
  ConfigZigbee();
  ~ConfigZigbee();
  ConfigZigbee(const ConfigZigbee&) = delete;
  ConfigZigbee& operator=(const ConfigZigbee&) = delete;
};
}  // namespace config
}  // namespace xassets