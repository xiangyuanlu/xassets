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

  int StripID(int index);
  int StripAddress(int index);
  string StripESN(int index);
  string StripName(int index);
  string StripVersion(int index);
  string StripInsMod(int index);
  string StringPair(int index);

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