#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {
namespace config {

class ConfigZigbeeNode : public Config {
 public:
  static ConfigZigbeeNode& GetInstance();

  int StripNum();

  int StripID(int index);
  int StripAddress(int index);
  int StripTrycnt(int index);
  string StripESN(int index);
  string StripName(int index);
  string StripVersion(int index);
  string StripInsMod(int index);
  string StringPair(int index);
  int AddStrip(int addr, string name, string ver, string pair);
  int UpdateStrip(int index, string esn, string insMd, string version);
  int UpdateStrip(int index, string name, string insMd, int tryCnt);
  int DeleteStrip(int index);

 private:
  ConfigZigbeeNode();
  ~ConfigZigbeeNode();
  ConfigZigbeeNode(const ConfigZigbeeNode&) = delete;
  ConfigZigbeeNode& operator=(const ConfigZigbeeNode&) = delete;
};
}  // namespace config
}  // namespace xassets