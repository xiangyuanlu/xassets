#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigGlobal : public Config {
 public:
  static ConfigGlobal& GetInstance();

  string GetWebPort();
  string GetWebIP();
  string GetLogDir();
  int GetLogLevel();
  int GetLogSize();
  int GetLogFileNum();

  string GetAuthPath();

 private:
  ConfigGlobal();
  ~ConfigGlobal();
  ConfigGlobal(const ConfigGlobal&) = delete;
  ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace config
}  // namespace xassets