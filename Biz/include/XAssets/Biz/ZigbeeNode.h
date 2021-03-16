
#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <ctime>
#include <string>

using json = nlohmann::json;
namespace xassets {

namespace biz {

class ZigbeeNode {
 public:
  ZigbeeNode(int id, int addr, const std::string& esn, const std::string& name,
             const std::string& port);
  ZigbeeNode();

 public:
  void SetLQI(int lqi);
  void SetID(int id);
  json ToJson();
  json ToJsonDetail();

  int GetID();
  int GetAddr();
  std::string GetESN();
  std::string GetName();
  std::string GetPort();

 private:
  time_t tmStart;
  int id;
  int addr;
  std::string esn;
  std::string name;
  std::string port;

  int lqi = -1;
};
}  // namespace biz
}  // namespace xassets