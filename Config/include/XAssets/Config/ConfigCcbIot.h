#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigCcbIot : public Config {
 public:
  static ConfigCcbIot& GetInstance();


  string GetModel(const string &key);

 private:
  ConfigCcbIot();
  ~ConfigCcbIot();
  ConfigCcbIot(const ConfigCcbIot&) = delete;
  ConfigCcbIot& operator=(const ConfigCcbIot&) = delete;
};

}  // namespace config
}  // namespace xassets