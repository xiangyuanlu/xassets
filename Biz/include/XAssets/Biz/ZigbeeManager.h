
#pragma once

#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeNode.h>
#include <XAssets/Config/ConfigZigbee.h>
#include <XAssets/Config/ConfigZigbeeNode.h>

#include <memory>
#include <string>

using namespace xassets::biz::transfer;
using namespace xassets::config;

namespace xassets {

namespace biz {

class ZigbeeManager {
 public:
  static ZigbeeManager& GetInstance();

 public:
  int AutoSearch(std::string& port, int action, std::string& devname, int id,
                 int addr);

 private:
  ZigbeeManager();
  ~ZigbeeManager();
  ZigbeeManager(const ZigbeeManager&) = delete;
  ZigbeeManager& operator=(const ZigbeeManager&) = delete;

 private:
  const static int MaxNodeNum = 256;

 private:
  std::shared_ptr<ZigbeeChannel> zigbees[2];
  std::shared_ptr<ZigbeeNode> nodes[MaxNodeNum];
};
}  // namespace biz
}  // namespace xassets