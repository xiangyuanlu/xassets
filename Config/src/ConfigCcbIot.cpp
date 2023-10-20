
#include <XAssets/Config/ConfigCcbIot.h>

namespace xassets {

namespace config {

ConfigCcbIot::ConfigCcbIot() {
  PeelFile("ccb_iot_model.yaml");
  fullPath = CurrentDir() + "/config/ccb_iot_model.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigCcbIot::~ConfigCcbIot() {}

ConfigCcbIot& ConfigCcbIot::GetInstance() {
  static ConfigCcbIot cfgIot;
  return cfgIot;
}

string ConfigCcbIot::GetModel(const string& key) {
  auto itm = nodeYml["model"]["key"];
  return itm.IsDefined() ? itm.as<string>() : key;
}

}  // namespace config
}  // namespace xassets
