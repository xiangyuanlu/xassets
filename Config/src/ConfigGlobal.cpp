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
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
int ConfigGlobal::GetLogLevel() {
  auto itm = nodeYml["log"]["level"];
  if (!itm.IsDefined()) {
    return 6;
  }
  return itm.as<int>();
}
int ConfigGlobal::GetLogFileNum() {
  auto itm = nodeYml["log"]["file_num"];
  if (!itm.IsDefined()) {
    return 10;
  }
  return itm.as<int>();
}

int ConfigGlobal::GetLogSize() {
  auto itm = nodeYml["log"]["file_size"];
  if (!itm.IsDefined()) {
    return 1024 * 1024;
  }
  return itm.as<int>();
}
string ConfigGlobal::GetLogDir() {
  auto itm = nodeYml["log"]["path"];
  if (!itm.IsDefined()) {
    return CurrentDir() + "/log";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetWebIP() {
  auto itm = nodeYml["web"]["ip"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetUploadPath() {
  auto itm = nodeYml["web"]["upload_path"];

  if (!itm.IsDefined()) {
    return "/xbrother/data/upload";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetDumpPath() {
  auto itm = nodeYml["breakpad"]["dump_path"];

  if (!itm.IsDefined()) {
    return "/xbrother/data/dump";
  }
  return itm.as<string>();
}

int ConfigGlobal::GetMode() {
  auto itm = nodeYml["mode"];
  if (!itm.IsDefined()) {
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