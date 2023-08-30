
#include <XAssets/Config/ConfigGpio.h>
#include <unistd.h>

namespace xassets {

namespace config {

ConfigGpio::ConfigGpio() {
  if(0 == access("/dev/i2c-2",F_OK)){
    fullPath = CurrentDir() + "/config/gpio_a3000.yaml";
    PeelFile("gpio_a3000.yaml");
  }else{
    PeelFile("gpio.yaml");
    fullPath = CurrentDir() + "/config/gpio.yaml";
  }
  nodeYml = YAML::LoadFile(fullPath);

  if (auto nodeIOs = nodeYml["gpios"]) {
    for (auto io : nodeIOs) {
      auto name = io["name"].as<string>();
      auto dir = io["dir"].as<string>();
      int port = io["num"].as<int>();
      if (gpios.count(name) == 0) {
        gpios[name] = make_shared<util::Gpio>(name, dir, port);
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
  return -10;
}
int ConfigGpio::OUT(const string& io, int val) {
  if (gpios.count(io) > 0) {
    return gpios[io]->OUT(val);
  }
  return -10;
}

}  // namespace config
}  // namespace xassets
