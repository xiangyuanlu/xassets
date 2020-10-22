#pragma once

#include <memory>
namespace xassets {

namespace biz {
namespace transfer {

class Transaction : public std::enable_shared_from_this<Transaction> {
 public:
  virtual int DO();
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
