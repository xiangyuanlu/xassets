
#include <XAssets/Biz/ZigbeeNode.h>
#include <XAssets/Config/ConfigZigbee.h>

using namespace xassets::config;
namespace xassets {

namespace biz {
ZigbeeNode::ZigbeeNode(int id, int addr, const std::string& esn,
                       const std::string& name, const std::string& port)
    : id(id), addr(addr), esn(esn), name(name), port(port) {
  tmStart = std::time(nullptr);
}

int ZigbeeNode::Match(ZigbeeNode* nodeO) {
  if (nodeO->esn == this->esn) return 0;

  if ((nodeO->port == this->port) && (nodeO->addr == this->addr)) return 0;

  return 1;
}
void ZigbeeNode::SetLQI(int lqi) { this->lqi = lqi; }
void ZigbeeNode::SetID(int id) { this->id = id; }

void ZigbeeNode::SetStatusAdd(int sts) { this->add_status = sts; }
void ZigbeeNode::SetStatusComm(int sts) { this->comm_status = sts; }
int ZigbeeNode::GetStatusComm() {
  comm_status = 0;
  if (lastBeat > 0) {
    auto& cfgZig = ConfigZigbee::GetInstance();
    int beatTime = cfgZig.GetRemoteHeartbeat(this->port) * 60 * 2;
    time_t tmNow = std::time(nullptr);
    if (tmNow - lastBeat > beatTime) {
      comm_status = 1;
    }
  }
  return comm_status;
}
void ZigbeeNode::SetName(const std::string& name) { this->name = name; }
void ZigbeeNode::SetAddr(int addr) { this->addr = addr; }

void ZigbeeNode::SetPort(const std::string& port) { this->port = port; }
void ZigbeeNode::SetESN(const std::string& esn) { this->esn = esn; }

void ZigbeeNode::HeartBeat(ZigbeeNode* node) {
    lastBeat = std::time(nullptr);
    if(node->lqi > 0) {
        lqi = node->lqi;
    }
}
json ZigbeeNode::ToJson() {
  json js;
  js["time"] = tmStart;
  js["esn"] = esn;
  js["addr"] = addr;
  return js;
}

json ZigbeeNode::ToJsonDetail() {
  json js;
  js["name"] = name;
  js["esn"] = esn;
  js["addr"] = addr;
  js["signal"] = lqi;
  js["power_mode"] = 0;
  js["power_value"] = -1;
  js["add_status"] = add_status;
  js["comm_status"] = GetStatusComm();
  return js;
}

int ZigbeeNode::GetAddr() { return addr; }
int ZigbeeNode::GetID() { return id; }
std::string ZigbeeNode::GetESN() { return esn; }
std::string ZigbeeNode::GetName() { return name; }
std::string ZigbeeNode::GetPort() { return port; }
int ZigbeeNode::GetAddStatus() { return add_status; }

}  // namespace biz
}  // namespace xassets