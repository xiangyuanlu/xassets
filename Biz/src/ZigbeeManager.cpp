
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigZigbeeNode.h>
#include <spdlog/spdlog.h>

#include <thread>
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
  return;
  std::thread trdWork(&ZigbeeManager::workLoop, this);
  trdWork.detach();

  zigbees[0] = std::make_shared<ZigbeeChannel>(
      "COM9", [&](std::shared_ptr<ZigbeeNode> node, int sts) {
        if (sts > 0) {
          SaveNode(node);
        } else if (sts == 0) {  // delete node
          std::unique_lock<mutex> lk(mtxNodesDel);
          qNodeDel.push(node);
        } else if (sts == -1) {  // heart beat
          for (int i = 1; i < MaxNodeNum; i++) {
            if (nodes[i] != nullptr) {
              if (nodes[i]->Match(node.get()) == 0) {
                nodes[i]->HeartBeat(node.get());
                break;
              }
            }
          }
        }
      });
  zigbees[1] = std::make_shared<ZigbeeChannel>(
      "COM10", [&](std::shared_ptr<ZigbeeNode> node, int sts) {
        if (sts > 0) {
          SaveNode(node);
        } else if (sts == 0) {  // delete node
          std::unique_lock<mutex> lk(mtxNodesDel);
          qNodeDel.push(node);
        } else if (sts == -1) {
          for (int i = 1; i < MaxNodeNum; i++) {
            if (nodes[i] != nullptr) {
              if (nodes[i]->Match(node.get()) == 0) {
                nodes[i]->HeartBeat(node.get());
                break;
              }
            }
          }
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

void ZigbeeManager::workLoop() {
  for (;;) {
    std::this_thread::sleep_for(10ms);

    std::shared_ptr<ZigbeeNode> node = nullptr;
    {
      std::unique_lock<mutex> lk(mtxNodesDel);

      if (qNodeDel.size() > 0) {
        node = qNodeDel.front();
        qNodeDel.pop();
      }
    }

    if (node != nullptr) {
      auto ptName = node->GetPort();
      auto addr = node->GetAddr();
      auto nId = node->GetID();
      SPDLOG_INFO("node logout-port:{0}-addr:{1}", ptName, addr);

      auto zChannel = zigbees[1];
      if (ptName == "COM9") {
        zChannel = zigbees[0];
      }
      char args[4];

      shared_ptr<Response> resp = nullptr;
      for (int i = 0; i < 3; i++) {  // try 3 times
        args[0] = 0;

        resp = zChannel->Set(addr, 0x23, args, 1);  // manual log out remote module

        if (resp != nullptr) {
          break;
        }
      }
      if (resp != nullptr || nId <= 0) {
        auto& zigCfg = ConfigZigbeeNode::GetInstance();

        DeleteNode(addr, ptName);
        zigCfg.DeleteNode(addr, ptName);

        zigCfg.Save();

        vector<string> esns;
        esns.push_back(node->GetESN());
        auto& mng = AssetsManager::GetInstance();

        mng.DeleteStrips(esns);
      }
    }
  }
}
int ZigbeeManager::DeleteNode(const std::string& esn, bool force) {
  return 0;
  std::unique_lock<mutex> lk(mtxNodes);

  for (int i = 1; i < MaxNodeNum; i++) {
    if (nodes[i] != nullptr) {
      auto nESN = nodes[i]->GetESN();
      if (nESN == esn) {
        if (force) {
          nodes[i]->SetID(-1);
        }
        std::unique_lock<mutex> lk(mtxNodesDel);
        qNodeDel.push(nodes[i]);
        return i;
      }
    }
  }

  return 0;
}

int ZigbeeManager::DeleteAllNode() {
  return 0;
  std::unique_lock<mutex> lk(mtxNodes);
  for (int i = 1; i < MaxNodeNum; i++) {
    if (nodes[i] != nullptr) {
      nodes[i]->SetID(-1);
      std::unique_lock<mutex> lk(mtxNodesDel);
      qNodeDel.push(nodes[i]);
    }
  }
  return 0;
}

int ZigbeeManager::DeleteNode(int addr, const std::string& ptName) {
  return 0;
  std::unique_lock<mutex> lk(mtxNodes);

  for (int i = 1; i < MaxNodeNum; i++) {
    if (nodes[i] != nullptr) {
      auto nAddr = nodes[i]->GetAddr();
      auto nPort = nodes[i]->GetPort();
      if ((nAddr == addr) && (nPort == ptName)) {
        nodes[i] = nullptr;

        return i;
      }
    }
  }

  return 0;
}
int ZigbeeManager::SaveNode(std::shared_ptr<ZigbeeNode> node) {
  return 0;
  auto& zigCfg = ConfigZigbeeNode::GetInstance();

  {
    std::unique_lock<mutex> lk(mtxNodes);

    for (int i = 1; i < MaxNodeNum; i++) {
      if (nodes[i] != nullptr) {
        if (nodes[i]->Match(node.get()) == 0) {
          nodes[i]->SetAddr(node->GetAddr());
          nodes[i]->SetName(node->GetName());
          nodes[i]->SetPort(node->GetPort());
          nodes[i]->SetESN(node->GetESN());
          nodes[i]->HeartBeat(node.get());
          int id = zigCfg.UpdateNode(node->GetESN(), node->GetAddr(),
                                     node->GetName(), node->GetPort());
          if (id > 0) {
            nodes[i]->SetID(id);
            zigCfg.Save();
          }
          return 0;
        }
      }
    }
  }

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
  return 0;
}
json ZigbeeManager::SearchResult(const std::string& port) {
  json js;

  return js;
  if (port == "COM9") {
    return zigbees[0]->JsonZigbee();
  } else if (port == "COM10") {
    return zigbees[1]->JsonZigbee();
  }

  return js;
}

std::shared_ptr<ZigbeeChannel> ZigbeeManager::GetZigbeeChannel(const std::string& port) {
  return nullptr;
  if (port == "COM9") {
    return zigbees[0];
  } else if (port == "COM10") {
    return zigbees[1];
  }
  return nullptr;
}

int ZigbeeManager::SetModuleParam(const std::string& port) {
  return -1;
  if (port == "COM9") {
    return zigbees[0]->SwitchMode(1);
  } else if (port == "COM10") {
    return zigbees[1]->SwitchMode(1);
  }
  return -1;
}

int ZigbeeManager::SetAddStatus(const std::string& port, int addr, int sts) {
  return 0;
  std::unique_lock<mutex> lk(mtxNodes);

  for (int i = 0; i < MaxNodeNum; i++) {
    if (nodes[i] != nullptr) {
      if ((nodes[i]->GetPort() == port) && (nodes[i]->GetAddr() == addr)) {
        nodes[i]->SetStatusAdd(sts);
        return i;
      }
    }
  }
  return 0;
}
bool ZigbeeManager::GetNodeStatusComm(const std::string& port, int addr, int sts) {
  return false;
  std::unique_lock<mutex> lk(mtxNodes);

  for (int i = 0; i < MaxNodeNum; i++) {
      if (nodes[i] != nullptr) {
          if ((nodes[i]->GetPort() == port) && (nodes[i]->GetAddr() == addr)) {
              return nodes[i]->GetStatusComm();
          }
      }
  }
  return false;
}
int ZigbeeManager::ModuleState(const std::string& port) {
  return -1;
  if (port == "COM9") {
    return zigbees[0]->ModuleState();
  } else if (port == "COM10") {
    return zigbees[1]->ModuleState();
  }
  return -1;
}
json ZigbeeManager::NodesInfo(const std::string& port, int add_status) {
  json js;
  return js;
  js["error_msg"] = "OK";
  js["error_code"] = "00";

  auto jsNodes = json::array();
  {
    std::unique_lock<mutex> lk(mtxNodes);

    for (int i = 0; i < MaxNodeNum; i++) {
      if (nodes[i] != nullptr) {
        if (nodes[i]->GetPort() == port) {
          if (add_status < 0 || add_status == nodes[i]->GetAddStatus()) {
            jsNodes.push_back(nodes[i]->ToJsonDetail());
          }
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
  return 0;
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