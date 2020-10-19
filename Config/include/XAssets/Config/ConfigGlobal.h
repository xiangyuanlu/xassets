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
  string GetVersion();
  int GetLogLevel();
  int GetLogSize();
  int GetLogFileNum();

  int GetMode();
  bool SetMode(int mode);

 private:
  ConfigGlobal();
  ~ConfigGlobal();
  ConfigGlobal(const ConfigGlobal&) = delete;
  ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace config
}  // namespace xassets