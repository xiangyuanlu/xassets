
#include <XAssets/Biz/ZigbeeNode.h>

namespace xassets {

namespace biz {
ZigbeeNode::ZigbeeNode(int id, int addr, const std::string& esn,
                       const std::string& name, const std::string& port)
    : id(id), addr(addr), esn(esn), name(name), port(port) {
  tmStart = std::time(nullptr);
}

void ZigbeeNode::SetLQI(int lqi) { this->lqi = lqi; }

json ZigbeeNode::ToJson() {
  json js;
  js["time"] = tmStart;
  js["esn"] = esn;
  js["addr"] = addr;
  return js;
}
}  // namespace biz
}  // namespace xassets