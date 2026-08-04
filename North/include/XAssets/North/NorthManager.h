#pragma once

#include <XAssets/North/XBRO/KEMQTT.h>

#include <map>
#include <memory>
#include <mutex>
using namespace std;
namespace xassets {
namespace north {

class NorthManager {
 public:
  static NorthManager& GetInstance();
  bool AddNorth(int index, int protocol = 1);
  void UpdateNorth(const string& key, int index, int protocol = 1);
  void ApplyMqttPolicy();
  void RefreshNorth();
  std::string GetStatus(const string& key);

 private:
  map<string, shared_ptr<KEMQTT>> mpKEMqtt;
  std::mutex mtxKEMqtt;
  std::mutex mtxRefresh;

 private:
  NorthManager();
  ~NorthManager();
  NorthManager(const NorthManager&) = delete;
  NorthManager& operator=(const NorthManager&) = delete;
};
}  // namespace north
}  // namespace xassets
