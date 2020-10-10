
#include <XAssets/Biz/AssetStrip.h>
#include <XAssets/Biz/Transfer/PairChannel.h>

namespace xassets {
namespace biz {

AssetStrip::AssetStrip(int id, int addr, int tryCnt, string esn, string name,
                       string version,
                       string insMod,  // instal mode
                       shared_ptr<transfer::Channel> channel)
    : id(id),
      addr(addr),
      tryCnt(tryCnt),
      esn(esn),
      name(name),
      version(version),
      insMod(insMod),
      channel(channel) {
  if (channel != nullptr) {
    if (auto pc = dynamic_pointer_cast<PairChannel>(channel)) {
      pc->AddPeriod(shared_ptr<Transaction>(this));
    }
  }
}

int AssetStrip::DO() {
  std::cout << "ok" << std::endl;
  return 0;
}
}  // namespace biz
}  // namespace xassets