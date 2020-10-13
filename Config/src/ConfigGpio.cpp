
#include <XAssets/Config/ConfigGpio.h>

namespace xassets {

namespace config {

ConfigGpio::ConfigGpio() {
  PeelFile("gpio.yaml");
  string fullPath = CurrentDir() + "/config/gpio.yaml";
  nodeYml = YAML::LoadFile(fullPath);

  if (auto nodeIOs = nodeYml["gpios"]) {
    for (auto io : nodeIOs) {
      auto name = io["name"].as<string>();
      auto dir = io["dir"].as<string>();
      int port = io["num"].as<int>();
      if (gpios.count(name) == 0) {
        gpios[name] = make_shared<util::Gpio>(name, dir, 12);
      }
    }
  }
}
ConfigGpio::~ConfigGpio() {}

ConfigGpio& ConfigGpio::GetInstance() {
  static ConfigGpio cfgGpio;
  return cfgGpio;
}

int ConfigGpio::IN(const string& io) {
  if (gpios.count(io) > 0) {
    return gpios[io]->IN();
  }
  return -2;
}
int ConfigGpio::OUT(const string& io, int val) {
  if (gpios.count(io) > 0) {
    return gpios[io]->OUT(val);
  }
  return -2;
}

void ConfigGpio::Save() {}

}  // namespace config
}  // namespace xassets
