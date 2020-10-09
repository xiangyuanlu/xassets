#include <XAssets/Biz/Transfer/Response.h>
#include <memory.h>

namespace xassets {
namespace biz {

namespace transfer {

Response::Response(char* frm, int len) {
  frame = new char[len];

  memcpy(frame, frm, len);
  length = len;
}
Response::~Response() {
  if (frame != nullptr) {
    delete[] frame;
  }
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets