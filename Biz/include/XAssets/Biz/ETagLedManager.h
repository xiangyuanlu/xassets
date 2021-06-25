#pragma once

#include <XAssets/Biz/AssetStrip.h>

#include <cinatra/nlohmann_json.hpp>
#include <map>
#include <memory>
#include <mutex>

using namespace nlohmann;

namespace xassets {
namespace biz {

class ETagLedManager {
 public:
  static ETagLedManager& GetInstance();

  int SetEtagLed(string&, bool gjMode = false);

  bool Done();

  json Result();

  int Reset();

 private:
  std::mutex mtxStrip;
  std::map<std::string, std::shared_ptr<AssetStrip>> mpStrip;

 private:
  ETagLedManager();
  ~ETagLedManager();
  ETagLedManager(const ETagLedManager&) = delete;
  ETagLedManager& operator=(const ETagLedManager&) = delete;
};
}  // namespace biz
}  // namespace xassets