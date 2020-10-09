

#pragma once

namespace xassets {

namespace biz {
namespace transfer {

class Channel {
 public:
  virtual int Start();
  virtual int Stop();
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets