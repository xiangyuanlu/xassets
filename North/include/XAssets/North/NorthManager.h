#pragma once

#include <XAssets/North/XBRO/KEMQTT.h>

#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
using namespace std;
namespace xassets {
namespace north {

class NorthManager {
 public:
  static NorthManager& GetInstance();
  bool AddNorth(int index, int protocol = 1);
  void UpdateNorth(const string& key, int index, int protocol = 1);
  void ApplyMqttPolicy();
  void RefreshNorth(bool forceReconnect = false);
  std::string GetStatus(const string& key);

 private:
  map<string, shared_ptr<KEMQTT>> mpKEMqtt;
  std::mutex mtxKEMqtt;
  std::mutex mtxRefresh;
  std::condition_variable cvRefresh;
  std::thread refreshThread;
  bool refreshPending = false;
  bool forceReconnectPending = false;
  bool stopping = false;

 private:
  shared_ptr<KEMQTT> CreateNorth(int index, int protocol);
  void RefreshWorker();
  void ReconcileNorth(bool forceReconnect);
  NorthManager();
  ~NorthManager();
  NorthManager(const NorthManager&) = delete;
  NorthManager& operator=(const NorthManager&) = delete;
};
}  // namespace north
}  // namespace xassets
