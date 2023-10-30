
#include <XAssets/Config/ConfigCcbIot.h>

namespace xassets {

namespace config {

ConfigCcbIot::ConfigCcbIot() {
  PeelFile("ccb_iot.yaml");
  fullPath = CurrentDir() + "/config/ccb_iot.yaml";
  nodeYml = YAML::LoadFile(fullPath);
  // part match
  auto itms = nodeYml["description"];
  for (const auto& itm : itms) {
    if (itm.IsMap()) {
      const YAML::Node& key = itm.first;
      const YAML::Node& val = itm.second;
      kvs[key.Scalar()] = val.Scalar();
    }
  }
}
ConfigCcbIot::~ConfigCcbIot() {}

ConfigCcbIot& ConfigCcbIot::GetInstance() {
  static ConfigCcbIot cfgIot;
  return cfgIot;
}

string ConfigCcbIot::GetModel(const string& key) {
  auto itm = nodeYml["description"]["key"];
  if (itm.IsDefined()) {
    itm.as<string>();
  } else {
    for (const auto& pair : kvs) {
      if (string::npos != pair.first.find(key)) {
        return pair.second;
      }
    }
  }
  return key;
}

}  // namespace config
}  // namespace xassets
