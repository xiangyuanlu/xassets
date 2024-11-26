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
  void UpdateNorth(const string& key, int index, int protocol = 1);
  void RefreshNorth();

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