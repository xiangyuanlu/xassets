#pragma once

namespace xassets {

namespace biz {
namespace transfer {

class Response {
 public:
  Response(char* frm, int len);
  ~Response();

 private:
  char* frame;
  int length;
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets