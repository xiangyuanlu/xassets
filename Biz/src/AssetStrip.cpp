
#include <XAssets/Biz/AssetStrip.h>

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
      insMod(insMod) {}

int AssetStrip::DO() { return 0; }
}  // namespace biz
}  // namespace xassets