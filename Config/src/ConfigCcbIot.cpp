
#include <XAssets/Config/ConfigCcbIot.h>
#include <spdlog/spdlog.h>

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
  if (kvs.find(key) != kvs.end()) {
    return kvs[key];
  } else {
    for (const auto& pair : kvs) {
      SPDLOG_TRACE("ccbiot part match key:{}  first:{}  second:{}", key,
                   pair.first, pair.second);
      if (string::npos != key.find(pair.first)) {
        kvs[key] = pair.second;
        return pair.second;
      }
    }
  }
  return key;
}

}  // namespace config
}  // namespace xassets
