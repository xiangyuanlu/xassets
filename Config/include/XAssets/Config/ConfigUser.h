
#pragma once

#include <XAssets/Config/Config.h>
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <mutex>

namespace xassets {

namespace config {

class ConfigUser : public Config {
 public:
  static ConfigUser& GetInstance();

  virtual void Save();

 public:
  bool UserCheck(string& name, string& psmd5);

 private:
  YAML::Node nodeYml;
  std::mutex mtxFile;

 private:
  ConfigUser();
  ~ConfigUser();
  ConfigUser(const ConfigUser&) = delete;
  ConfigUser& operator=(const ConfigUser&) = delete;
};
}  // namespace config
}  // namespace xassets