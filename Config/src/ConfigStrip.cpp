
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

}  // namespace config
}  // namespace xassets
