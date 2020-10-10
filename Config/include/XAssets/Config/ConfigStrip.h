#pragma once

#include <XAssets/Config/Config.h>
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <mutex>

namespace xassets {
namespace config {

class ConfigStrip : public Config {
 public:
  static ConfigStrip& GetInstance();

  int StripNum();

  virtual void Save();

 private:
  YAML::Node nodeYml;
  std::mutex mtxFile;

 private:
  ConfigStrip();
  ~ConfigStrip();
  ConfigStrip(const ConfigStrip&) = delete;
  ConfigStrip& operator=(const ConfigStrip&) = delete;
};
}  // namespace config
}  // namespace xassets