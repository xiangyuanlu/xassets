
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
    }
  }
}
ConfigGpio::~ConfigGpio() {}

ConfigGpio& ConfigGpio::GetInstance() {
  static ConfigGpio cfgGpio;
  return cfgGpio;
}

int ConfigGpio::IN(const string& io) { return 0; }
int ConfigGpio::OUT(const string& io, int val) { return 0; }

void ConfigGpio::Save() {}

}  // namespace config
}  // namespace xassets
