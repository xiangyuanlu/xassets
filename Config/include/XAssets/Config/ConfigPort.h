#pragma once

#include <XAssets/Config/Config.h>
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <mutex>

namespace xassets {
namespace config {

class ConfigPort : public Config {
 public:
  static ConfigPort& GetInstance();

  int PortNum();
  string PortName(int index);
  string PortPair(int index);
  virtual void Save();

 private:
  YAML::Node nodeYml;
  std::mutex mtxFile;

 private:
  ConfigPort();
  ~ConfigPort();
  ConfigPort(const ConfigPort&) = delete;
  ConfigPort& operator=(const ConfigPort&) = delete;
};
}  // namespace config
}  // namespace xassets