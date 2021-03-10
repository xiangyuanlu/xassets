
#pragma once

#include <string>

namespace xassets {

namespace biz {

class ZigbeeNode {
 public:
  ZigbeeNode(int id, int addr, const std::string& esn, const std::string& name,
             const std::string& port);
  ZigbeeNode();

 private:
  int id;
  int addr;
  std::string esn;
  std::string name;
  std::string port;
};
}  // namespace biz
}  // namespace xassets