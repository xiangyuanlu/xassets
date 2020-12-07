#pragma once
#include <XAssets/Biz/Transfer/Response.h>

#include <memory>
namespace xassets {

namespace biz {
namespace transfer {

class Transaction : public std::enable_shared_from_this<Transaction> {
 public:
  virtual int DO();
  virtual int DO(std::shared_ptr<Response> resp);
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
