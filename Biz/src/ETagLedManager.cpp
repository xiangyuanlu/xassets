#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETagLedManager.h>

namespace xassets {
namespace biz {
ETagLedManager::ETagLedManager() {}
ETagLedManager::~ETagLedManager() {}
ETagLedManager& ETagLedManager::GetInstance() {
  static ETagLedManager eLed;
  return eLed;
}

bool ETagLedManager::Done(const std::string& cID) { return true; }

int ETagLedManager::SetEtagLed(string args) {
  json js = json::parse(args);
  if (js.is_null()) {
    return -1;
  }
  json jsData = js["data"];

  auto& am = AssetsManager::GetInstance();

  std::unique_lock<std::mutex> lk(mtxStrip);
  for (auto jsStrip : jsData) {
    std::string rid = jsStrip["u_id"].get<std::string>();
    auto strip = am.GetStrip(rid);

    mpStrip[rid] = strip;
    if (strip != nullptr) {
    }
  }
}
}  // namespace biz
}  // namespace xassets