
#include <XAssets/Biz/ETag.h>

#include <iomanip>
#include <iostream>
#include <sstream>
namespace xassets {
namespace biz {

const string ETag::UStatus[] = {
    "告警", "空闲", "占用", "预占用", "查找定位", "下架", "上架",
};
ETag::ETag(int idx) : index(idx) {}

json ETag::ToJson() {
  json js;
  js["index"] = index + 1;
  js["has_eic"] = hasEic;
  js["id"] = tID;
  js["u_pos"] = uNum <= 0 ? 1 : uNum;
  js["bus_status"] = uStat < UStatus->length() ? UStatus[uStat] : "-";
  js["red"] = (ledSts >> 4) & 0x0f;
  js["blue"] = (ledSts >> 0) & 0x0f;
  std::stringstream ss;
  ss << std::put_time(std::localtime(&updateTime), "%H:%M:%S");
  js["time"] = ss.str();
  return js;
}
void ETag::Update(uint16_t sts) { ledSts = sts; }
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
  uStat = status & 0xff;
  uNum = (status >> 8) & 0xff;

  hasEic = 1;
  if (ida == 0xffff && idb == 0xffff && idc == 0xffff && idd == 0xffff) {
    hasEic = 0;
  }
  updateTime = std::time(nullptr);
}
string ETag::ID() { return tID; }

}  // namespace biz
}  // namespace xassets