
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
          SaveNode(node);
        } else {
        }
      });
  zigbees[1] = std::make_shared<ZigbeeChannel>(
      "COM10", [&](std::shared_ptr<ZigbeeNode> node, int sts) {
        if (sts > 0) {
          SaveNode(node);
        } else {
        }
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

    if (id < MaxNodeNum && id > 0) {
      nodes[id] = std::make_shared<ZigbeeNode>(id, addr, esn, name, port);
    }
  }
}

int ZigbeeManager::SaveNode(std::shared_ptr<ZigbeeNode> node) {
  auto& zigCfg = ConfigZigbeeNode::GetInstance();

  int id = zigCfg.AddNode(node->GetAddr(), node->GetESN(), node->GetName(),
                          node->GetPort());
  if (id > 0) {
    node->SetID(id);
    zigCfg.Save();

    std::unique_lock<mutex> lk(mtxNodes);

    if (id > 0 && id < MaxNodeNum) {
      nodes[id] = node;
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

std::shared_ptr<ZigbeeChannel> ZigbeeManager::GetZigbeeChannel(
    const std::string& port) {
  if (port == "COM9") {
    return zigbees[0];
  } else if (port == "COM10") {
    return zigbees[1];
  }
  return nullptr;
}

json ZigbeeManager::NodesInfo(const std::string& port) {
  json js;
  js["error_msg"] = "OK";
  js["error_code"] = "00";

  auto jsNodes = json::array();
  {
    std::unique_lock<mutex> lk(mtxNodes);

    for (int i = 0; i < MaxNodeNum; i++) {
      if (nodes[i] != nullptr) {
        if (nodes[i]->GetPort() == port) {
          jsNodes.push_back(nodes[i]->ToJsonDetail());
        }
      }
    }
  }

  json jsData;
  jsData["nodes"] = jsNodes;

  js["data"] = jsData;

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