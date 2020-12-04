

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

string ConfigZigbee::GetDevName() {
  auto itm = nodeYml["dev_info"]["name"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
string ConfigZigbee::GetDevPwd() {
  auto itm = nodeYml["dev_info"]["password"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
int ConfigZigbee::GetZigbeeMode() {
  auto itm = nodeYml["dev_info"]["mode"];
  if (!itm.IsDefined()) {
    return 0;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeeChannel() {
  auto itm = nodeYml["dev_info"]["channel"];
  if (!itm.IsDefined()) {
    return 11;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeePanID() {
  auto itm = nodeYml["dev_info"]["panid"];
  if (!itm.IsDefined()) {
    return 0x01;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetZigbeeAddr() {
  auto itm = nodeYml["dev_info"]["addr"];
  if (!itm.IsDefined()) {
    return 0xff01;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetPowerLevel() {
  auto itm = nodeYml["dev_info"]["power_level"];
  if (!itm.IsDefined()) {
    return 3;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetTryNum() {
  auto itm = nodeYml["dev_info"]["retry_num"];
  if (!itm.IsDefined()) {
    return 30;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetTryInterval() {
  auto itm = nodeYml["dev_info"]["retry_interval"];
  if (!itm.IsDefined()) {
    return 10;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetSerialRate() {
  auto itm = nodeYml["dev_info"]["serial_rate"];
  if (!itm.IsDefined()) {
    return 115200;
  }
  return itm.as<int>();
}
}  // namespace config
}  // namespace xassets
