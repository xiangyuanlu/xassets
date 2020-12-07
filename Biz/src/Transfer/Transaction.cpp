
#include <XAssets/Biz/Transfer/Transaction.h>
namespace xassets {

namespace biz {
namespace transfer {

int Transaction::DO() { return 0; }
int Transaction::DO(std::shared_ptr<Response> resp) { return 0; }
}  // namespace transfer
}  // namespace biz
}  // namespace xassets