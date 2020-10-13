
#pragma once

#include <XAssets/Config/Config.h>
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <mutex>

namespace xassets {

namespace config {

class ConfigGpio : public Config {
 public:
  static ConfigGpio& GetInstance();

  virtual void Save();

 public:
  int IN(const string& io);
  int OUT(const string& io, int val);

 private:
  YAML::Node nodeYml;
  std::mutex mtxFile;

 private:
  ConfigGpio();
  ~ConfigGpio();
  ConfigGpio(const ConfigGpio&) = delete;
  ConfigGpio& operator=(const ConfigGpio&) = delete;
};
}  // namespace config
}  // namespace xassets