#pragma once

#include <XAssets/Biz/Transfer/Channel.h>
#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Biz/Transfer/Response.h>
#include <XAssets/Util/SerialPort.h>

#include <functional>
#include <iostream>
#include <list>
#include <memory>
#include <queue>

using namespace xassets::util;
using namespace xassets::biz::transfer;

using namespace std;
namespace xassets {

namespace biz {
namespace transfer {

class PairChannel : public Channel {
 public:
  PairChannel(const string &master, const string &slave);

  ~PairChannel();
  int Start() override;
  int Stop() override;

 private:
  bool disposed;
  int running;  //
  std::shared_ptr<SerialPort> serialPorts[2];

  shared_ptr<Request> reqs[256];
  std::list<std::function<int(void)>> lstPeriod;  // period query
  std::list<std::function<int(void)>> lstFault;   // fault query

 private:
  void recvLoop(int index);
  void workLoop();

  shared_ptr<Response> Query(int addr, int cmd, int reg, int num);
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
