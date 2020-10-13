
#include <XAssets/Config/ConfigPort.h>

namespace xassets {

namespace config {

ConfigPort::ConfigPort() {
  PeelFile("port.yaml");
  fullPath = CurrentDir() + "/config/port.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigPort::~ConfigPort() {}

ConfigPort& ConfigPort::GetInstance() {
  static ConfigPort cfgPort;
  return cfgPort;
}

int ConfigPort::PortNum() {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    return pNode.size();
  }
  return 0;
}
string ConfigPort::PortName(int index) {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    return pNode[index]["name"].as<string>();
  }
  return "";
}

string ConfigPort::PortName(string alias) {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    for (auto port : pNode) {
      auto pAlias = port["alias"].as<string>();
      if (pAlias == alias) {
        return port["name"].as<string>();
      }
    }
  }
  return "";
}
string ConfigPort::PortPair(int index) {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    return pNode[index]["pair"].as<string>();
  }
  return "";
}

}  // namespace config
}  // namespace xassets
