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

bool ETagLedManager::Done() {
  std::unique_lock<std::mutex> lk(mtxStrip);
  for (auto strip : mpStrip) {
    if (strip.second != nullptr) {
      if (strip.second->LedDone() == false) {
        return false;
      }
    }
  }
  return true;
}

int ETagLedManager::SetEtagLed(string& args, bool gjMode) {
  json js = json::parse(args);
  if (js.is_null()) {
    return -1;
  }
  json jsData = js["data"];
  auto& am = AssetsManager::GetInstance();
  for (auto jsStrip : jsData) {
    std::string rid = jsStrip["u_id"].get<std::string>();
    auto strip = am.GetStrip(rid, false);

    if (strip == nullptr) {
      strip = make_shared<AssetStrip>(-256, -256, 0, rid, "", "", "", nullptr);
    }
    mpStrip[rid] = strip;
    if (strip == nullptr) continue;

    strip->ResetLed();
    auto uSts = jsStrip["u_status"];
    if (!uSts.is_array()) continue;

    for (auto sts : uSts) {
      if (!sts.contains("index")) continue;
      if (sts.contains("status")) {
        auto ledIdx = sts["index"].get<int>();
        auto ledSts = sts["status"].get<int>();
        if (gjMode) {
          strip->SetLed(ledIdx - 1, ledSts + 4);
        } else {
          if (ledSts >= 4) {
            ledSts = -1;
          }
          strip->SetLed(ledIdx - 1, ledSts);
        }

      } else {
        auto ledIdx = sts["index"].get<int>();
        strip->SetLed(ledIdx - 1, -2);
      }
    }
  }
  return 0;
}

int ETagLedManager::Reset() {
  auto& am = AssetsManager::GetInstance();

  std::unique_lock<std::mutex> lk(mtxStrip);
  for (auto strip : mpStrip) {
    if (strip.second != nullptr) {
      strip.second->ResetLed();
    }
  }
  mpStrip.clear();

  return 0;
}
json ETagLedManager::Result() {
  json result;

  int eCode = 0;
  auto jsData = json::array();
  std::unique_lock<std::mutex> lk(mtxStrip);
  for (auto strip : mpStrip) {
    if (strip.second != nullptr) {
      auto ledR = strip.second->LedResult();
      jsData.push_back(strip.second->LedJson());
      if (ledR != 0) {
        eCode = -5;
      }
    }
  }
  result["err_code"] = eCode < 0 ? -5 : 0;
  result["data"] = jsData;
  return result;
}
}  // namespace biz
}  // namespace xassets