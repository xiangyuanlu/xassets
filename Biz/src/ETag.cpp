
#include <XAssets/Biz/ETag.h>

namespace xassets {
namespace biz {

ETag::ETag(int idx) : index(idx) {}

json ETag::ToJson() {
  json js;
  js["index"] = index + 1;
  js["has_eic"] = 0;
  js["id"] = "000000000";
  js["u_pos"] = 1;
  js["bus_status"] = "good";
  js["red"] = 1;
  js["blue"] = 1;
  js["time"] = 0;
  return js;
}
}  // namespace biz
}  // namespace xassets