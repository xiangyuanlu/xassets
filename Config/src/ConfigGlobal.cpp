#include <XAssets/Config/ConfigGlobal.h>

#include <fstream>

namespace xassets {
namespace config {

ConfigGlobal::ConfigGlobal() {
  PeelFile("config.yaml");
  string fullPath = CurrentDir() + "/config.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigGlobal::~ConfigGlobal() {}
ConfigGlobal& ConfigGlobal::GetInstance() {
  static ConfigGlobal cfgSys;
  return cfgSys;
}

string ConfigGlobal::GetWebPort() {
  string port = nodeYml["web"].as<string>();
  return port;
}
int ConfigGlobal::GetLogLevel() {
  int level = nodeYml["log"]["log_level"].as<int>();
  return level;
}
int ConfigGlobal::GetLogFileNum() {
  int num = nodeYml["log"]["file_num"].as<int>();
  return num;
}

int ConfigGlobal::GetLogSize() {
  int size = nodeYml["log"]["file_size"].as<int>();
  return size;
}
string ConfigGlobal::GetLogDir() {
  auto itm = nodeYml["log"]["path"];
  if (itm.IsNull()) {
    return CurrentDir() + "/logs";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetWebIP() {
  auto itm = nodeYml["web"]["ip"];
  if (itm.IsNull()) {
    return "";
  }
  return itm.as<string>();
}

void ConfigGlobal::Save() {}
}  // namespace config
}  // namespace xassets