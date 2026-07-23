#pragma once

#include <map>
#include <memory>
#include <mutex>

#include "XAssets/Biz/Monitor/Telemetry.h"
using namespace std;
// using namespace xassets::biz::monitor;

namespace xassets {
namespace biz {

class XDUDManager {
 public:
  static XDUDManager& GetInstance();
  void SetTimeSync(const string& ip, bool autoSync, bool nowSync);
  int Invalidate(int mod);
  void BlingBling();

private:
  XDUDManager();
  ~XDUDManager();
  XDUDManager(const XDUDManager&) = delete;
  XDUDManager& operator=(const XDUDManager&) = delete;

 private:
  const int ValuePushMax = 5 * 60;
  time_t timeInvalid = 0;
  std::map<std::string, shared_ptr<Telemetry>> mpTelemetry;
  std::string name = "XDUD-G3000";
  std::string cid = "0_001";  // id in cmdb
  std::string timeServer;
  bool autoSync;
  pthread_t syncThread;
  std::mutex timeSyncMutex;

  int prevValue[20] = {
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
  };
  int prevTime[20] = {0};

  std::string prevTxtValue[20] = {
      "", "", "", "", "", "", "", "", "", "",
      "", "", "", "", "", "", "", "", "", "",
  };

  int ioValue[16] = {
      0, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
  };  // all_power p1,p2 ,p1_now,p2_now,do1,do2

  shared_ptr<fstream> eth0Status;
  shared_ptr<fstream> eth1Status;

 private:
  void AddTelemetry(string parentId);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter,
                    function<int(string)> setter);

  void CheckIO();
  void TimeSync();
};
}  // namespace biz
}  // namespace xassets
