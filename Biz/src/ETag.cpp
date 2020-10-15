
#include <XAssets/Biz/ETag.h>

#include <iomanip>
#include <iostream>
#include <sstream>
namespace xassets {
namespace biz {

ETag::ETag(int idx) : index(idx) {}

json ETag::ToJson() {
  json js;
  js["index"] = index + 1;
  js["has_eic"] = uStat;
  js["id"] = tID;
  js["u_pos"] = uNum;
  js["bus_status"] = "good";
  js["red"] = 1;
  js["blue"] = 1;
  js["time"] = updateTime;
  return js;
}

void ETag::Update(uint16_t ida, uint16_t idb, uint16_t idc, uint16_t idd,
                  uint16_t status) {
  std::stringstream ss;
  ss << std::setfill('0') << std::hex << std::uppercase;
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(ida & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((ida >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idb & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idb >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idc & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idc >> 8) & 0xff));
  ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idd & 0xff));
  ss << std::setw(2)
     << static_cast<unsigned>((unsigned char)((idd >> 8) & 0xff));
  tID = ss.str();
  uNum = status & 0xff;
  uStat = (status >> 8) & 0xff;

  updateTime = std::time(nullptr);
}
}  // namespace biz
}  // namespace xassets