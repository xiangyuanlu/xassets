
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
  int Match(ZigbeeNode* nodeO);
  void SetLQI(int lqi);
  void SetID(int id);
  void SetStatusAdd(int sts);
  void SetStatusComm(int sts);
  int GetStatusComm();
  void SetName(const std::string& name);
  void SetAddr(int addr);
  void SetPort(const std::string& port);
  void SetESN(const std::string& esn);

  void HeartBeat(ZigbeeNode* node);

  json ToJson();
  json ToJsonDetail();

  int GetID();
  int GetAddr();
  std::string GetESN();
  std::string GetName();
  std::string GetPort();
  int GetAddStatus();

 private:
  time_t tmStart;
  time_t lastBeat = 0;

  int add_status = 0;   // 0 not added 1:add
  int comm_status = 0;  // 0 ok,1 error
  int id;
  int addr;
  std::string esn;
  std::string name;
  std::string port;

  int lqi = -1;
};
}  // namespace biz
}  // namespace xassets