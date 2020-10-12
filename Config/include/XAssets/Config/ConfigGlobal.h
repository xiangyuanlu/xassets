#pragma once

#include <XAssets/Config/Config.h>
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <mutex>

namespace xassets {
namespace config {

class ConfigGlobal : public Config {
 public:
  static ConfigGlobal& GetInstance();

  virtual void Save();

  string GetWebPort();
  string GetWebIP();
  string GetLogDir();
  int GetLogLevel();
  int GetLogSize();
  int GetLogFileNum();

  string GetAuthPath();

 private:
  YAML::Node nodeYml;
  std::mutex mtxFile;

 private:
  ConfigGlobal();
  ~ConfigGlobal();
  ConfigGlobal(const ConfigGlobal&) = delete;
  ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace config
}  // namespace xassets