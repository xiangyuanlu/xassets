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

  string GetUploadPath();
  string GetWWWPath();
  string GetDumpPath();
  int GetMode();
  bool SetMode(int mode);

  int GetThresHumi();
  int GetThresTempe();
  int GetPushAll();
  int GetWtdMode();
  int GetWtdPeriod();
  string GetWtdApp();

 private:
  ConfigGlobal();
  ~ConfigGlobal();
  ConfigGlobal(const ConfigGlobal&) = delete;
  ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace config
}  // namespace xassets