
#include <XAssets/Config/ConfigStrip.h>

namespace xassets {

namespace config {

ConfigStrip::ConfigStrip() {
  PeelFile("strip.yaml");
  string fullPath = CurrentDir() + "/config/strip.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigStrip::~ConfigStrip() {}

ConfigStrip& ConfigStrip::GetInstance() {
  static ConfigStrip cfgStrip;
  return cfgStrip;
}

void ConfigStrip::Save() {}

int ConfigStrip::StripNum() {
  auto pNode = nodeYml["strips"];
  if (pNode) {
    return pNode.size();
  }
  return 0;
}

int ConfigStrip::StripID(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["id"].as<int>();
  }
  return 0;
}
int ConfigStrip::StripAddress(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["addr"].as<int>();
  }
  return 0;
}
string ConfigStrip::StripESN(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["esn"].as<string>();
  }
  return "";
}
string ConfigStrip::StripName(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["name"].as<string>();
  }
  return "";
}
string ConfigStrip::StripVersion(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["ver"].as<string>();
  }
  return "";
}
string ConfigStrip::StripInsMod(int index) {
  // inst
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["inst"].as<string>();
  }
  return "";
}
string ConfigStrip::StringPair(int index) {
  auto pNode = nodeYml["strips"][index];
  if (pNode) {
    return pNode["pair"].as<string>();
  }
  return "";
}

}  // namespace config
}  // namespace xassets
