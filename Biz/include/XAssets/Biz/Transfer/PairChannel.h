#pragma once

#include <XAssets/Biz/Transfer/Channel.h>
#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Biz/Transfer/Response.h>
#include <XAssets/Biz/Transfer/Transaction.h>
#include <XAssets/Util/SerialPort.h>

#include <atomic>
#include <condition_variable>
#include <functional>
#include <iostream>
#include <list>
#include <memory>
#include <mutex>
#include <queue>
#include <vector>
#include <absl/synchronization/mutex.h>
#include <array>
#include <thread>

using namespace xassets::util;
using namespace xassets::biz::transfer;

using namespace std;
namespace xassets {

namespace biz {
namespace transfer {

typedef struct REQUEST_CHANNEL{
  int idx;
  std::weak_ptr<Request> req;
} ReqChannel;

class PairChannel : public Channel {
 public:
  PairChannel(const string& master, const string& slave);

  ~PairChannel();
  int Start() override;
  int Stop() override;
  string ID() override;
  int Match(const string& com1, const string& com2) override;
  tuple<string, string, string> PortInfo() override;

  //对返回rsp的请求,要写返回req的fun来辅助
  shared_ptr<Request> QuerySync(int addr, int cmd, int reg, int num);
  shared_ptr<Request> SetSync(int addr, int cmd, char* args, int len);

  shared_ptr<Response> Query(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, char* args,
                                 int len) override;
  shared_ptr<Response> Set(int addr, int cmd, char* args, int len) override;
  shared_ptr<Request> SetAsync(int addr, int cmd, int reg, int num,
                               const char* buffer, int len) override;
  void AddRealWork(shared_ptr<Transaction> trans);
  void AddPeriod(weak_ptr<Transaction> trans);
  void RemovePeriod(weak_ptr<Transaction> trans);
  void ReOpenPort();

 private:
  atomic_int workPortIndex = 0;
  std::string port1;
  std::string port2;
  std::string id;
  vector<std::thread> vcTrdHandle;

  std::atomic_bool running = true;  //
  bool port_is_open = false;
  std::shared_ptr<SerialPort> serialPorts[2];

  int portNice[256];
  std::mutex mtxAllReqs;
  shared_ptr<Request> reqs[256];

  std::mutex mtxReq;
  std::condition_variable cndReq;
  shared_ptr<Request> reqRealtime;

  std::mutex lstMtx;
  std::list<weak_ptr<Transaction>> lstPeriod;  // period query
  std::list<weak_ptr<Transaction>> lstFault;   // fault query

  std::atomic<int> threadRunning{0};

  absl::Mutex mutex_low;
  std::queue<ReqChannel> prio_low;
  absl::Mutex mutex_hig;
  std::queue<ReqChannel> prio_hig;
  absl::Mutex mutex_reqs;
  std::array<std::weak_ptr<Request>, 256> req_all;
  

 private:
  shared_ptr<Request> getReq(int addr);
  int setReq(int addr, shared_ptr<Request> reqNew);
  void recvLoop(int index);
  void workLoop();
  void workPeriod();

};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
