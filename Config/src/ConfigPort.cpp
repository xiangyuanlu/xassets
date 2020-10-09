
#include <XAssets/Config/ConfigPort.h>

namespace xassets {

namespace config {

ConfigPort::ConfigPort() {
  PeelFile("port.yaml");
  string fullPath = CurrentDir() + "/config/port.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigPort::~ConfigPort() {}

ConfigPort& ConfigPort::GetInstance() {
  static ConfigPort cfgPort;
  return cfgPort;
}

void ConfigPort::Save() {}

}  // namespace config
}  // namespace xassets
