
#include <XAssets/Config/ConfigMetricId.h>
#include <spdlog/spdlog.h>

namespace xassets {

namespace config {

ConfigMetricId::ConfigMetricId() {
  PeelFile("metricid.yaml");
  fullPath = CurrentDir() + "/config/metricid.yaml";
  nodeYml = YAML::LoadFile(fullPath);
  for (auto it = nodeYml.begin(); it != nodeYml.end(); it++) {
    kvs[it->first.as<std::string>()] = it->second.as<std::string>();
    vks[it->second.as<std::string>()] = it->first.as<std::string>();
  }
}  // namespace config
ConfigMetricId::~ConfigMetricId() {}

ConfigMetricId& ConfigMetricId::GetInstance() {
  static ConfigMetricId cfgIot;
  return cfgIot;
}

string ConfigMetricId::GetModel(const string& key) {
  if (kvs.find(key) != kvs.end()) {
    return kvs[key];
  } else {
    for (const auto& pair : kvs) {
      if (string::npos != key.find(pair.first)) {
        kvs[key] = pair.second;
        return pair.second;
      }
    }
  }
  SPDLOG_ERROR("metricid part match failed key:{}  ", key);
  return key;
}

string ConfigMetricId::GetReverse(const string& key) {
  if (vks.find(key) != vks.end()) {
    return vks[key];
  }
  return key;
}

}  // namespace config
}  // namespace xassets
