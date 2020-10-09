#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>

#include "Response.h"

using namespace std;
namespace xassets {

namespace biz {
namespace transfer {

class Request {
 public:
  Request(char addr, char cmd, int reg, int num);
  ~Request();

  shared_ptr<Response> Wait(int to);

  void Ack(char *frm, int num);

 private:
  char *frm;
  int frmLen;

  shared_ptr<Response> resp;

  std::mutex mtx;
  std::condition_variable cond;
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets