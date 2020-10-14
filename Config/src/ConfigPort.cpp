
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
string ConfigPort::PortAlias(int index) {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    return pNode[index]["alias"].as<string>();
  }
  return "";
}

tuple<int, string> ConfigPort::PortName(string alias) {
  if (alias == "") return {-1, ""};
  auto pNode = nodeYml["ports"];
  if (pNode) {
    int index = 0;
    for (auto port : pNode) {
      auto pAlias = port["alias"].as<string>();
      if (pAlias == alias) {
        return {index, port["name"].as<string>()};
      }
      index++;
    }
  }
  return {-1, ""};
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
