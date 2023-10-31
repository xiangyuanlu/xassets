
#include <XAssets/Config/ConfigCcbIot.h>

namespace xassets {

namespace config {

ConfigCcbIot::ConfigCcbIot() {
  PeelFile("ccb_iot.yaml");
  fullPath = CurrentDir() + "/config/ccb_iot.yaml";
  nodeYml = YAML::LoadFile(fullPath);
  for (auto it = nodeYml.begin(); it != nodeYml.end(); it++) {
    kvs[it->first.as<std::string>()] = it->second.as<std::string>();
  }
}  // namespace config
ConfigCcbIot::~ConfigCcbIot() {}

ConfigCcbIot& ConfigCcbIot::GetInstance() {
  static ConfigCcbIot cfgIot;
  return cfgIot;
}

string ConfigCcbIot::GetModel(const string& key) {
  for (const auto& pair : kvs) {
    if (string::npos != key.find(pair.first)) {
      return pair.second;
    }
  }
  return key;
}

}  // namespace config
}  // namespace xassets
