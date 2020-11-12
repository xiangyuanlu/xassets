

#pragma once
#include <iostream>
#include <memory>
#include <tuple>

#include "Request.h"
#include "Response.h"
using namespace std;
namespace xassets {

namespace biz {
namespace transfer {

class Channel {
 public:
  virtual int Start() = 0;
  virtual int Stop() = 0;
  virtual string ID() = 0;
  virtual int Match(const string& com1, const string& com2) = 0;

  virtual tuple<string, string, string> PortInfo() = 0;
  virtual shared_ptr<Response> Query(int addr, int cmd, int reg, int num) = 0;
  virtual shared_ptr<Request> QueryAsync(int addr, int cmd, int reg,
                                         int num) = 0;
  virtual shared_ptr<Request> QueryAsync(int addr, int cmd, char* args, int len) = 0;
  virtual shared_ptr<Response> Set(int addr, int cmd, char* args, int len) = 0;
  virtual shared_ptr<Request> SetAsync(int addr, int cmd, int reg, int num,
                                       const char* buffer, int len) = 0;
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets