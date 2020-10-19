#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigGpio.h>

#include <fstream>

namespace xassets {
namespace config {

ConfigGlobal::ConfigGlobal() {
  PeelFile("global.yaml");
  fullPath = CurrentDir() + "/config/global.yaml";
  nodeYml = YAML::LoadFile(fullPath);

  auto& cfgIO = ConfigGpio::GetInstance();
}
ConfigGlobal::~ConfigGlobal() {}
ConfigGlobal& ConfigGlobal::GetInstance() {
  static ConfigGlobal cfgSys;
  return cfgSys;
}

string ConfigGlobal::GetWebPort() {
  auto itm = nodeYml["web"]["port"];
  if (itm.IsNull()) {
    return "";
  }
  return itm.as<string>();
}
int ConfigGlobal::GetLogLevel() {
  auto itm = nodeYml["log"]["level"];
  if (itm.IsNull()) {
    return 6;
  }
  return itm.as<int>();
}
int ConfigGlobal::GetLogFileNum() {
  auto itm = nodeYml["log"]["file_num"];
  if (itm.IsNull()) {
    return 10;
  }
  return itm.as<int>();
}

int ConfigGlobal::GetLogSize() {
  auto itm = nodeYml["log"]["file_size"];
  if (itm.IsNull()) {
    return 1024 * 1024;
  }
  return itm.as<int>();
}
string ConfigGlobal::GetLogDir() {
  auto itm = nodeYml["log"]["path"];
  if (itm.IsNull()) {
    return CurrentDir() + "/log";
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

string ConfigGlobal::GetVersion() {
    auto itm = nodeYml["version"];
    if (itm.IsNull()) {
        return "V1.0";
    }
    return itm.as<string>();
}

int ConfigGlobal::GetMode() {
  auto itm = nodeYml["mode"];
  if (itm.IsNull()) {
    return 0;
  }
  return itm.as<int>();
}

bool ConfigGlobal::SetMode(int mode) {
  nodeYml["mode"] = mode;
  Save();
  return true;
}

}  // namespace config
}  // namespace xassets