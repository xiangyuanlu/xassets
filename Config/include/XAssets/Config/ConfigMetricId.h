#pragma once

#include <XAssets/Config/Config.h>

#include <unordered_map>
namespace xassets {
namespace config {

class ConfigMetricId : public Config {
 public:
  static ConfigMetricId& GetInstance();

  string GetModel(const string& key);

 private:
  ConfigMetricId();
  ~ConfigMetricId();
  ConfigMetricId(const ConfigMetricId&) = delete;
  ConfigMetricId& operator=(const ConfigMetricId&) = delete;
  std::unordered_map<string, string> kvs;
};

}  // namespace config
}  // namespace xassets