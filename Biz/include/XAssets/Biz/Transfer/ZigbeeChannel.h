#pragma once

#include <XAssets/Util/SerialPort.h>

#include <memory>
#include <mutex>
#include <tuple>
#include <vector>

#include "Channel.h"

using namespace xassets::util;
namespace xassets {

namespace biz {
namespace transfer {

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

  shared_ptr<Response> Query(int mod, char* args, int length, int to = 500);

 private:
  int running = -1;
  std::shared_ptr<SerialPort> serialPort;
  int portID;
  std::vector<pthread_t> threadIDs;
  void recvLoop();
  void workLoop();

  std::mutex mtxReq;
  shared_ptr<Request> reqsZigbeeTemp[16];
  shared_ptr<Request> reqsZigbeePerm[16];
  static const int MaxStripNum = 256;
  shared_ptr<Request> reqs[MaxStripNum];
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
