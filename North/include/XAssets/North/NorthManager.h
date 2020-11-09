#pragma once

#include <XAssets/North/XBRO/KEMQTT.h>

#include <map>
#include <memory>
using namespace std;
namespace xassets {
namespace north {

class NorthManager {
 public:
  static NorthManager& GetInstance();

 private:
  map<string, shared_ptr<KEMQTT>> mpKEMqtt;

 private:
  NorthManager();
  ~NorthManager();
  NorthManager(const NorthManager&) = delete;
  NorthManager& operator=(const NorthManager&) = delete;
};
}  // namespace north
}  // namespace xassets