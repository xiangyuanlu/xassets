#pragma once

#include <XAssets/Config/Config.h>

#include <unordered_map>
namespace xassets {
namespace config {

class ConfigCcbIot : public Config {
 public:
  static ConfigCcbIot& GetInstance();

  string GetModel(const string& key);

 private:
  ConfigCcbIot();
  ~ConfigCcbIot();
  ConfigCcbIot(const ConfigCcbIot&) = delete;
  ConfigCcbIot& operator=(const ConfigCcbIot&) = delete;
  std::unordered_map<string, string> kvs;
};

}  // namespace config
}  // namespace xassets