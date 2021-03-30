#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigZigbeeNode : public Config {
 public:
  static ConfigZigbeeNode& GetInstance();

  int NodeNum();

  int NodeID(int index);
  int NodeAddress(int index);
  int NodeTrycnt(int index);
  string NodeESN(int index);
  string NodeName(int index);
  string NodePort(int index);

  int AddNode(int addr, string ens, string name, string port);
  int UpdateNode(string esn, int addr, string name, string port);
  int UpdateNode(int index, string esn, string name, string port);
  int DeleteNode(int index);
  int DeleteNode(int addr, const string& port);

 private:
  ConfigZigbeeNode();
  ~ConfigZigbeeNode();
  ConfigZigbeeNode(const ConfigZigbeeNode&) = delete;
  ConfigZigbeeNode& operator=(const ConfigZigbeeNode&) = delete;
};
}  // namespace config
}  // namespace xassets