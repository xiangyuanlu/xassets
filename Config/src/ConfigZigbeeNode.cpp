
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

int ConfigZigbeeNode::StripNum() {
  auto pNode = nodeYml["strips"];
  if (pNode) {
    return pNode.size();
  }
  return 0;
}

int ConfigZigbeeNode::StripID(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["id"].as<int>();
  }
  return 0;
}
int ConfigZigbeeNode::StripAddress(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["addr"].as<int>();
  }
  return 0;
}
int ConfigZigbeeNode::StripTrycnt(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["tryCnt"].as<int>();
  }
  return 0;
}
string ConfigZigbeeNode::StripESN(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["esn"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::StripName(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["name"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::StripVersion(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["ver"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::StripInsMod(int index) {
  // inst
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["inst"].as<string>();
  }
  return "";
}
string ConfigZigbeeNode::StringPair(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["pair"].as<string>();
  }
  return "";
}

int ConfigZigbeeNode::AddStrip(int addr, string name, string ver, string pair) {
  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["strips"];

  for (int i = 0; i < pNode.size(); i++) {
    auto idx = pNode[i]["id"].as<int>();
    if (idx == 0) {
      pNode[i]["id"] = i + 1;
      pNode[i]["addr"] = addr;
      pNode[i]["name"] = name;
      pNode[i]["ver"] = ver;
      pNode[i]["pair"] = pair;
      return i + 1;
    }
  }
  return -1;
}
int ConfigZigbeeNode::UpdateStrip(int index, string esn, string insMd,
                                  string version) {
  if (index <= 0) return 0;
  index--;

  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["strips"];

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
  auto insMdO = pNode[index]["inst"].as<string>();
  if (insMdO != insMd) {
    pNode[index]["inst"] = insMd;
    fileChanged = true;
  }
  auto versionO = pNode[index]["ver"].as<string>();
  if (versionO != version) {
    pNode[index]["ver"] = version;
    fileChanged = true;
  }
  if (fileChanged) {
    std::ofstream fout(fullPath);

    fout << nodeYml;
    fileChanged = false;
  }
  return 0;
}

int ConfigZigbeeNode::UpdateStrip(int index, string name, string insMd,
                                  int tryCnt) {
  if (index <= 0) return 0;
  index--;
  std::unique_lock<mutex> lk(mtxFile);
  auto pNode = nodeYml["strips"];

  auto idxO = pNode[index]["id"].as<int>();
  if (idxO <= 0) {
    pNode[index]["id"] = index + 1;
    fileChanged = true;
  }

  auto nameO = pNode[index]["name"].as<string>();
  if (nameO != name) {
    pNode[index]["name"] = name;
    fileChanged = true;
  }

  auto insMdO = pNode[index]["inst"].as<string>();
  if (insMdO != insMd) {
    pNode[index]["inst"] = insMd;
    fileChanged = true;
  }

  auto retryO = pNode[index]["tryCnt"].as<int>();
  if (retryO != tryCnt) {
    pNode[index]["tryCnt"] = tryCnt;
    fileChanged = true;
  }
  if (fileChanged) {
    std::ofstream fout(fullPath);

    fout << nodeYml;
    fileChanged = false;
  }
  return 0;
}

int ConfigZigbeeNode::DeleteStrip(int index) {
  if (index <= 0) return 0;
  index--;

  auto pNode = nodeYml["strips"];

  pNode[index]["id"] = 0;
  pNode[index]["addr"] = -1;
  pNode[index]["esn"] = "";
  pNode[index]["name"] = "";
  pNode[index]["pair"] = "";
  pNode[index]["inst"] = "";
  pNode[index]["ver"] = "";

  FileChange();
  // Save();
  return 0;
}

}  // namespace config
}  // namespace xassets
