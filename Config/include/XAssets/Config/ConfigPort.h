#pragma once

#include <XAssets/Config/Config.h>

#include <tuple>
using namespace std;
namespace xassets {
namespace config {

class ConfigPort : public Config {
 public:
  static ConfigPort& GetInstance();

  int PortNum();
  string PortAlias(int index);
  tuple<int, string> PortName(string name);
  string PortPair(int index);

  int UpdatePair(const string& pair);
  int DeletePair(const string& pair);

 private:
  ConfigPort();
  ~ConfigPort();
  ConfigPort(const ConfigPort&) = delete;
  ConfigPort& operator=(const ConfigPort&) = delete;
};
}  // namespace config
}  // namespace xassets