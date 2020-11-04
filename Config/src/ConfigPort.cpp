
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

int ConfigPort::UpdatePair(const string& pair) {
  std::unique_lock<mutex> lk(mutex);
  int pos = pair.find("-");
  if (pos <= 0) return -1;

  auto changed = false;
  int master = std::stoi(pair.substr(0, pos));
  int slave = std::stoi(pair.substr(pos + 1));

  if (auto node = nodeYml["ports"][master - 1]) {
    auto po = node["pair"].as<string>();
    if (po != pair) {
      node["pair"] = pair;
      changed = true;
    }
  }
  if (auto node = nodeYml["ports"][slave - 1]) {
    auto po = node["pair"].as<string>();
    if (po != pair) {
      node["pair"] = pair;
      changed = true;
    }
  }

  if (changed) {
    fileChanged = true;
    Save();
  }
  return 0;
}
int ConfigPort::DeletePair(const string& pairDel) {
  auto pNode = nodeYml["ports"];
  if (pNode) {
    for (auto port : pNode) {
      auto pair = port["pair"].as<string>();
      if (pair == pairDel) {
        port["pair"] = "";
        fileChanged = true;
      }
    }
  }
  return 0;
}

}  // namespace config
}  // namespace xassets
