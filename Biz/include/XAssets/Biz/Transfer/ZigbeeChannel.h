#pragma once
#include <XAssets/Biz/Transfer/Transaction.h>
#include <XAssets/Util/SerialPort.h>

#include <condition_variable>
#include <list>
#include <memory>
#include <mutex>
#include <tuple>
#include <vector>

#include "Channel.h"

using namespace xassets::util;
namespace xassets {

namespace biz {
namespace transfer {

enum ZigbeeState {
  IDLE = 0,
  ZigbeeParam,
  ZigbeeSearch,
  ZigbeeWork,

};
class ZigbeeChannel : public Channel {
 public:
  ZigbeeChannel(std::string com);
  ~ZigbeeChannel();

 public:
  int Start() override;
  int Stop() override;
  string ID() override;
  int Match(const string& com1, const string& com2) override;
  tuple<string, string, string> PortInfo() override;
  shared_ptr<Response> Query(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, char* args,
                                 int len) override;
  shared_ptr<Response> Set(int addr, int cmd, char* args, int len) override;
  shared_ptr<Request> SetAsync(int addr, int cmd, int reg, int num,
                               const char* buffer, int len) override;

  int Ack(int addr, int cmd, char* args, int len);
  shared_ptr<Response> Query(int mod, char* args, int length, int to = 500);

  void AddCallback(int index, weak_ptr<Transaction> tran);

  int SwitchMode(int mode);

  void SetSearchParam(int addr, string& name) {nextZigbeeAddr = addr;};
 private:
  int running = -1;
  ZigbeeState zigState = IDLE;
  std::shared_ptr<SerialPort> serialPort;
  int portID;
  std::string portName;
  std::vector<pthread_t> threadIDs;
  void recvLoop();
  void workLoop();

  std::mutex mtxReq;
  shared_ptr<Request> reqsZigbeeTemp[16];
  shared_ptr<Request> reqsZigbeePerm[16];
  static const int MaxStripNum = 256;
  shared_ptr<Request> reqs[MaxStripNum];
  weak_ptr<Transaction> trans[MaxStripNum];

  int workTranIndex = 0;
  std::mutex mtxResp;
  std::condition_variable cvResp;
  std::list<shared_ptr<Response>> lstResp;
  int nextZigbeeAddr = 1;
 private:
  int AddResp(shared_ptr<Response> r);
  shared_ptr<Response> GetResp();
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
