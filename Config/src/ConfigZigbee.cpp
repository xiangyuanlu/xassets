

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
int ConfigZigbee::GetFrameInternal(const string& portName) {
  auto itm = nodeYml[portName]["frame_internal"];
  if (!itm.IsDefined()) {
    return 2;
  }
  return itm.as<int>();
}
int ConfigZigbee::GetFrameLength(const string& portName) {
  auto itm = nodeYml[portName]["frame_length"];
  if (!itm.IsDefined()) {
    return 100;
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
int ConfigZigbee::GetRemoteAutoTime(const string& portName) {
  auto itm = nodeYml[portName]["remote"]["auto_time"];
  if (!itm.IsDefined()) {
    return 30;
  }
  return itm.as<int>();
}

int ConfigZigbee::SetZigbeeChannel(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["channel"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetZigbeePanID(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["panid"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetZigbeeAddr(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["addr"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetPowerLevel(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["power_level"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetTryNum(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["retry_num"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetTryInterval(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["retry_interval"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetFrameInternal(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["frame_internal"] = value;
  FileChange();
  // Save();
  return 0;
}
int ConfigZigbee::SetFrameLength(const string& portName, int value) {
  auto itm = nodeYml[portName];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["frame_length"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemotePower(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["power_level"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteHeartbeat(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["heart_interval"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteTryNum(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["retry_num"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteCollectCycle(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["collect_cycle"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteTempThres(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["temp_threshold"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteHumiThres(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["humi_threshold"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteInsMod(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["install_mode"] = value;
  FileChange();
  // Save();
  return 0;
}

int ConfigZigbee::SetRemoteAutoTime(const string& portName, int value) {
  auto itm = nodeYml[portName]["remote"];
  if (!itm.IsDefined()) {
    return -1;
  }
  itm["auto_time"] = value;
  FileChange();
  // Save();
  return 0;
}

}  // namespace config
}  // namespace xassets
