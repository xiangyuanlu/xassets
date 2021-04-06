
#include <XAssets/Config/ConfigZigbeeNode.h>

#include <fstream>
namespace xassets {

namespace config {

ConfigZigbeeNode::ConfigZigbeeNode() {
  PeelFile("zigbeenode.yaml");
  fullPath = CurrentDir() + "/config/zigbeenode.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigZigbeeNode::~ConfigZigbeeNode() {}

ConfigZigbeeNode& ConfigZigbeeNode::GetInstance() {
  static ConfigZigbeeNode cfgStrip;
  return cfgStrip;
}

int ConfigZigbeeNode::NodeNum() {
  auto pNode = nodeYml["nodes"];
  if (pNode) {
    return pNode.size();
  }
  return 0;
}

int ConfigZigbeeNode::NodeID(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["id"].as<int>();
  }
  return 0;
}
int ConfigZigbeeNode::NodeAddress(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["addr"].as<int>();
  }
  return 0;
}
int ConfigZigbeeNode::NodeTrycnt(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["tryCnt"].as<int>();
  }
  return 0;
}
string ConfigZigbeeNode::NodeESN(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["esn"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::NodeName(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["name"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::NodePort(int index) {
  auto pNode = nodeYml["nodes"][index];
  if (pNode) {
    return pNode["port"].as<string>();
  }
  return "";
}

int ConfigZigbeeNode::AddNode(int addr, string esn, string name, string port) {
  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["nodes"];

  for (int i = 0; i < pNode.size(); i++) {
    auto idx = pNode[i]["id"].as<int>();
    if (idx <= 0) {
      pNode[i]["id"] = i + 1;
      pNode[i]["addr"] = addr;
      pNode[i]["name"] = name;
      pNode[i]["esn"] = esn;
      pNode[i]["port"] = port;
      fileChanged = true;
      return i + 1;
    }
  }
  return -1;
}

int ConfigZigbeeNode::UpdateNode(string esn, int addr, string name,
                                 string port) {
  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["nodes"];

  for (int i = 0; i < pNode.size(); i++) {
    if (pNode[i]["esn"].as<string>() == esn ||
    (addr == pNode[i]["addr"].as<int>() && port == pNode[i]["port"].as<string>())) {
      pNode[i]["id"] = i + 1;
      pNode[i]["addr"] = addr;
      pNode[i]["name"] = name;
      pNode[i]["esn"] = esn;
      pNode[i]["port"] = port;
      fileChanged = true;
      return i + 1;
    }
  }
  return -1;
}

int ConfigZigbeeNode::UpdateNode(int index, string esn, string name,
                                 string port) {
  if (index <= 0) return 0;
  index--;

  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["nodes"];

  auto idxO = pNode[index]["id"].as<int>();
  if (idxO <= 0) {
    pNode[index]["id"] = index + 1;
    fileChanged = true;
  }

  auto esnO = pNode[index]["esn"].as<string>();
  if (esnO != esn) {
    pNode[index]["esn"] = esn;
    fileChanged = true;
  }
  auto nameO = pNode[index]["name"].as<string>();
  if (nameO != name) {
    pNode[index]["name"] = name;
    fileChanged = true;
  }
  auto portO = pNode[index]["port"].as<string>();
  if (portO != port) {
    pNode[index]["port"] = port;
    fileChanged = true;
  }
  if (fileChanged) {
    std::ofstream fout(fullPath);

    fout << nodeYml;
    fileChanged = false;
  }
  return 0;
}

int ConfigZigbeeNode::DeleteNode(int index) {
  if (index <= 0) return 0;
  index--;

  auto pNode = nodeYml["nodes"];

  pNode[index]["id"] = 0;
  pNode[index]["addr"] = -1;
  pNode[index]["esn"] = "";
  pNode[index]["name"] = "";
  pNode[index]["port"] = "";
  pNode[index]["mode"] = "";

  FileChange();
  // Save();
  return 0;
}

int ConfigZigbeeNode::DeleteNode(int addr, const string& port) {
  auto pNode = nodeYml["nodes"];
  for (int i = 0; i < pNode.size(); i++) {
    auto nAddr = pNode[i]["addr"].as<int>();
    auto nPort = pNode[i]["port"].as<string>();
    if ((nAddr == addr) && (nPort == port)) {
      pNode[i]["id"] = 0;
      pNode[i]["addr"] = -1;
      pNode[i]["name"] = "";
      pNode[i]["esn"] = "";
      pNode[i]["port"] = "";
      fileChanged = true;
      return i + 1;
    }
  }

  FileChange();
  // Save();
  return 0;
}

}  // namespace config
}  // namespace xassets
