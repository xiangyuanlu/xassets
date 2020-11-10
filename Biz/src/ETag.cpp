
#include <XAssets/Biz/ETag.h>
#include <XAssets/Biz/Monitor/MetricManager.h>

#include <iomanip>
#include <iostream>
#include <sstream>
namespace xassets {
namespace biz {

const string ETag::UStatus[] = {
    "告警", "空闲", "占用", "预占用", "查找定位", "下架", "上架",
};

ETag::ETag(int idx) : index(idx) {}

ETag::ETag(int idx, const string& cId) : index(idx), cid(cId) {
  string rs_id = "2_" + to_string(idx + 101) + "_1";
  string rs_name = to_string(idx +1) + "U 标签Id号";
  AddTelemetry(rs_id, rs_name, "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(tID);
  });

  rs_id = "2_" + to_string(idx + 101) + "_2";
  rs_name = to_string(idx +1) + "U U位高度";
  AddTelemetry(rs_id, rs_name, "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(EnvTxt(uNum));
  });

  rs_id = "2_" + to_string(idx + 101) + "_3";
  rs_name = to_string(idx +1) + "U 标签状态";
  AddTelemetry(rs_id, rs_name, "string", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(EnvTxt(uStat));
  });

  rs_id = "2_" + to_string(idx + 101) + "_4";
  rs_name = to_string(idx +1) + "U U位灯状态";
  AddTelemetry(rs_id, rs_name, "int", "", [&]() -> shared_ptr<Metric> {
      return make_shared<Metric>(EnvTxt(ledSts));
  });
}

string ETag::EnvTxt(int val) {
  if (val >= 0x7fff) return "";
  if (val == 0x7fee) return "Error";
  stringstream ss;
  ss << fixed << setprecision(2) << val * 0.01f;
  return ss.str();
}

void ETag::AddTelemetry(string id, string name, string vtype, string unit,
                        function<shared_ptr<Metric>()> getter) {
    auto tid = cid + "_" + id;
    auto telem =
            std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit, getter);

    mpTelemetry.push_back(telem);

    MetricManager::GetInstance().AddTelemetry(telem);
}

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
void ETag::Update(uint16_t sts) {
  ledSts = sts;
  mpTelemetry[3]->Invalidate();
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
  uStat = status & 0xff;
  uNum = (status >> 8) & 0xff;

  hasEic = 1;
  if (ida == 0xffff && idb == 0xffff && idc == 0xffff && idd == 0xffff) {
    hasEic = 0;
  }
  updateTime = std::time(nullptr);

  for (auto tele : mpTelemetry) {
    tele->Invalidate();
  }
}
string ETag::ID() { return tID; }

}  // namespace biz
}  // namespace xassets