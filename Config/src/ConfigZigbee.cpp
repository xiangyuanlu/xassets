

#include <XAssets/Config/ConfigZigbee.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>

CMRC_DECLARE(yaml);
CMRC_DECLARE(misc);
namespace xassets {
namespace config {
ConfigZigbee::ConfigZigbee() {
  PeelFile("zigbee.yaml");
  fullPath = CurrentDir() + "/config/zigbee.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigZigbee::~ConfigZigbee() {}
ConfigZigbee& ConfigZigbee::GetInstance() {
  static ConfigZigbee cfgZig;
  return cfgZig;
}

string ConfigZigbee::GetDevName(const string& portName) {
  auto itm = nodeYml[portName]["name"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
string ConfigZigbee::GetDevPwd(const string& portName) {
  auto itm = nodeYml[portName]["password"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
int ConfigZigbee::GetZigbeeMode(const string& portName) {
  auto itm = nodeYml[portName]["mode"];
  if (!itm.IsDefined()) {
    return 0;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeeChannel(const string& portName) {
  auto itm = nodeYml[portName]["channel"];
  if (!itm.IsDefined()) {
    return 11;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeePanID(const string& portName) {
  auto itm = nodeYml[portName]["panid"];
  if (!itm.IsDefined()) {
    return 0x01;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeeAddr(const string& portName) {
  auto itm = nodeYml[portName]["addr"];
  if (!itm.IsDefined()) {
    return 0xff01;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetPowerLevel(const string& portName) {
  auto itm = nodeYml[portName]["power_level"];
  if (!itm.IsDefined()) {
    return 3;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetTryNum(const string& portName) {
  auto itm = nodeYml[portName]["retry_num"];
  if (!itm.IsDefined()) {
    return 30;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetTryInterval(const string& portName) {
  auto itm = nodeYml[portName]["retry_interval"];
  if (!itm.IsDefined()) {
    return 10;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetSerialRate(const string& portName) {
  auto itm = nodeYml[portName]["serial_rate"];
  if (!itm.IsDefined()) {
    return 115200;
  }
  return itm.as<int>();
}

int ConfigZigbee::GetRemotePower(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["power_level"];
  if (!itm.IsDefined()) {
    return 3;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetRemoteHeartbeat(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["heart_interval"];
  if (!itm.IsDefined()) {
    return 60;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetRemoteTryNum(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["retry_num"];
  if (!itm.IsDefined()) {
    return 3;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetRemoteCollectCycle(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["collect_cycle"];
  if (!itm.IsDefined()) {
    return 5;
  }
  return itm.as<int>();
}

int ConfigZigbee::GetRemoteTempThres(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["temp_threshold"];
  if (!itm.IsDefined()) {
    return 1;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetRemoteHumiThres(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["humi_threshold"];
  if (!itm.IsDefined()) {
    return 1;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetRemoteInsMod(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["install_mode"];
  if (!itm.IsDefined()) {
    return 1;
  }
  return itm.as<int>();
}
}  // namespace config
}  // namespace xassets
