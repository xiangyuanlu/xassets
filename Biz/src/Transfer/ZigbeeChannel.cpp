
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>

namespace xassets {

namespace biz {
namespace transfer {

int ZigbeeChannel::Start() { return 0; }
int ZigbeeChannel::Stop() { return 0; }

int ZigbeeChannel::Match(const string& com1, const string& com2) { return 0; }

shared_ptr<Response> ZigbeeChannel::Query(int addr, int cmd, int reg, int num) {
  return nullptr;
}
shared_ptr<Request> ZigbeeChannel::QueryAsync(int addr, int cmd, int reg,
                                              int num) {
  return nullptr;
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets