#pragma once

#include "Channel.h"
namespace xassets {

namespace biz {
namespace transfer {

class ZigbeeChannel : public Channel {
 public:
  int Start() override;
  int Stop() override;
  int Match(const string& com1, const string& com2) override;
  shared_ptr<Response> Query(int addr, int cmd, int reg, int num) override;

  shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num) override;
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
