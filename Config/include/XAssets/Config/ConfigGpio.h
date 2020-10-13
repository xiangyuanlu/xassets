
#pragma once

#include <XAssets/Config/Config.h>
#include <XAssets/Util/Gpio.h>

namespace xassets {

namespace config {

class ConfigGpio : public Config {
 public:
  static ConfigGpio& GetInstance();

 public:
  int IN(const string& io);
  int OUT(const string& io, int val);

 private:
  std::map<string, shared_ptr<util::Gpio>> gpios;

 private:
  ConfigGpio();
  ~ConfigGpio();
  ConfigGpio(const ConfigGpio&) = delete;
  ConfigGpio& operator=(const ConfigGpio&) = delete;
};
}  // namespace config
}  // namespace xassets