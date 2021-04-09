
#pragma once

#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeNode.h>
#include <XAssets/Config/ConfigZigbee.h>
#include <XAssets/Config/ConfigZigbeeNode.h>

#include <cinatra/nlohmann_json.hpp>
#include <memory>
#include <mutex>
#include <queue>
#include <string>

using json = nlohmann::json;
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

  json SearchResult(const std::string& port);

  json NodesInfo(const std::string& port, int add_status = -1);

  int ModuleState(const std::string& port);

  int SetModuleParam(const std::string& port);
  int SetAddStatus(const std::string& port, int addr,
                   int sts);  // zigbee strip add status
  bool GetNodeStatusComm(const std::string& port, int addr,
                   int sts);
  std::shared_ptr<ZigbeeChannel> GetZigbeeChannel(const std::string& port);

 private:
  ZigbeeManager();
  ~ZigbeeManager();
  ZigbeeManager(const ZigbeeManager&) = delete;
  ZigbeeManager& operator=(const ZigbeeManager&) = delete;

 private:
  int SaveNode(std::shared_ptr<ZigbeeNode> node);
  int DeleteNode(int addr, const std::string& ptName);

 public:
  int DeleteNode(const std::string& esn, bool force);
  int DeleteAllNode();

 private:
  const static int MaxNodeNum = 256;

 private:
  std::shared_ptr<ZigbeeChannel> zigbees[2];

  std::mutex mtxNodes;
  std::shared_ptr<ZigbeeNode> nodes[MaxNodeNum];

  std::mutex mtxNodesDel;
  std::queue<std::shared_ptr<ZigbeeNode>> qNodeDel;

 private:
  void workLoop();
};
}  // namespace biz
}  // namespace xassets