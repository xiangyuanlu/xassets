
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETag.h>
#include <XAssets/Biz/Monitor/MetricManager.h>

namespace xassets {
namespace biz {

const string ETag::UStatus[] = {
    "告警", "空闲", "占用", "预占用", "查找定位", "下架", "上架",
};
ETag::ETag(string esn, string pid, int idx)
    : stripESN(esn), parentID(pid), index(idx) {
  cid = pid + "_" + std::to_string(idx + 1);
  // AddTelemetry();
  AddTelemetry("1", "标签Id号", "string", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(tID);
  });
  AddTelemetry("2", "U位高度", "string", "", [&]() -> shared_ptr<Metric> {
    //  auto n = (uNum < 1) ? 1 : uNum;
    //  std::cout << n << std::endl;
    return make_shared<Metric>(std::to_string(uNum));
  });
  AddTelemetry("3", "标签状态", "string", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(std::to_string(hasEic));
  });

  AddTelemetry("4", "U位灯状态", "string", "", [&]() -> shared_ptr<Metric> {
    json jsLed;
    jsLed["red"] = (ledSts >> 4) & 0x0f;
    jsLed["blue"] = (ledSts >> 0) & 0x0f;
    return make_shared<Metric>(jsLed.dump());
  });

  AddTelemetry(
      "1", "自定义标签信息", "string", "",
      [&]() -> shared_ptr<Metric> { return make_shared<Metric>("hello word"); },
      [&](string args) -> int { return 0; });
  AddTelemetry(
      "2", "机柜信息", "string", "",
      [&]() -> shared_ptr<Metric> { return nullptr; },
      [&](string args) -> int {
        auto &am = xassets::biz::AssetsManager::GetInstance();
        auto strip = am.GetStrip(stripESN);
        if (strip == nullptr) {
          return 1;
        }

        json js = json::parse(args);
        if (js.is_null()) {
          return 2;
        }

        int rc = 0;

        try {
          auto tid = js["id"].get<string>();
          auto u_len = js["u_len"].get<int>();
          auto sts = js["status"].get<int>();

          return strip->SetCabInfo(index, tid, u_len, sts);
        } catch (const exception &e) {
          rc = 3;
        }

        return rc;
      });
}

void ETag::AddTelemetry() {
  auto telem = std::make_shared<Telemetry>(parentID, cid,
                                           "标签" + std::to_string(index + 1));

  mpTelemetry[cid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}
void ETag::AddTelemetry(string id, string name, string vtype, string unit,
                        function<shared_ptr<Metric>()> getter) {
  auto idN = "2_10" + std::to_string(index + 1) + "_" + id;
  auto tid = parentID + "_" + idN;
  auto telem = std::make_shared<Telemetry>(parentID, tid, idN, name, vtype,
                                           unit, getter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void ETag::AddTelemetry(string id, string name, string vtype, string unit,
                        function<shared_ptr<Metric>()> getter,
                        function<int(string)> setter) {
  auto idN = "3_10" + std::to_string(index + 1) + "_" + id;
  auto tid = parentID + "_" + idN;
  auto telem = std::make_shared<Telemetry>(parentID, tid, idN, name, vtype,
                                           unit, getter, setter);

  mpTelemetry[tid] = telem;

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

int ETag::Invalidate() {
  for (auto tele : mpTelemetry) {
    tele.second->Invalidate();
  }
}
void ETag::Update(uint16_t sts) {
  ledSts = sts;
  Invalidate();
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

  Invalidate();
}
string ETag::ID() { return tID; }

}  // namespace biz
}  // namespace xassets