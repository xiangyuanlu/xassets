
#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <ctime>
using namespace std;

using json = nlohmann::json;
namespace xassets {

namespace biz {

class ETag {
 public:
  ETag(int index);

 public:
  json ToJson();
  void Update(uint16_t ledSts);
  void Update(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
              uint16_t status);

  string ID();

 private:
  static const string UStatus[];
  time_t updateTime = 0;
  int index;
  string tID;
  int hasEic = 0;
  int uNum = 0;
  int uStat = 0;
  uint16_t ledSts=0;
};
}  // namespace biz
}  // namespace xassets