
#include <XAssets/Biz/ZigbeeNode.h>

namespace xassets {

namespace biz {
ZigbeeNode::ZigbeeNode(int id, int addr, const std::string& esn,
                       const std::string& name, const std::string& port)
    : id(id), addr(addr), esn(esn), name(name), port(port) {}
}  // namespace biz
}  // namespace xassets