
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigZigbeeNode.h>

namespace xassets {

namespace biz {

ZigbeeManager::~ZigbeeManager() {
  zigbees[0] = nullptr;
  zigbees[1] = nullptr;
}
ZigbeeManager& ZigbeeManager::GetInstance() {
  static ZigbeeManager mng;
  return mng;
}
ZigbeeManager::ZigbeeManager() {
  zigbees[0] = std::make_shared<ZigbeeChannel>(
      "COM9", [&](std::shared_ptr<ZigbeeNode> node, int sts) {
        if (sts > 0) {
        } else {
        }
      });
  zigbees[1] = std::make_shared<ZigbeeChannel>(
      "COM10", [&](std::shared_ptr<ZigbeeNode> node, int sts) {

      });

  zigbees[0]->Start();
  zigbees[1]->Start();

  auto& cfgZigNodes = ConfigZigbeeNode::GetInstance();
  for (int i = 0; i < MaxNodeNum; i++) {
    nodes[i] = nullptr;
  }
  auto num = cfgZigNodes.NodeNum();
  for (auto i = 0; i < num; i++) {
    auto id = cfgZigNodes.NodeID(i);
    auto addr = cfgZigNodes.NodeAddress(i);
    auto esn = cfgZigNodes.NodeESN(i);
    auto name = cfgZigNodes.NodeName(i);
    auto port = cfgZigNodes.NodePort(i);

    if (id < MaxNodeNum) {
      nodes[id] = std::make_shared<ZigbeeNode>(id, addr, esn, name, port);
    }
  }
}

json ZigbeeManager::SearchResult(const std::string& port) {
  if (port == "COM9") {
    return zigbees[0]->JsonZigbee();
  } else if (port == "COM10") {
    return zigbees[1]->JsonZigbee();
  }

  json js;

  return js;
}

int ZigbeeManager::AutoSearch(std::string& port, int action,
                              std::string& devname, int id, int addr) {
  if (port == "COM9") {
    if (action <= 0) {
      addr = -1;
    }
    zigbees[0]->AutoSearch(addr, devname, id);
  } else if (port == "COM10") {
    if (action <= 0) {
      addr = -1;
    }
    zigbees[1]->AutoSearch(addr, devname, id);
  }
  return 0;
}

}  // namespace biz
}  // namespace xassets