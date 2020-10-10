
#include <XAssets/Biz/AssetStrip.h>

namespace xassets {
namespace biz {

AssetStrip::AssetStrip(int id, int addr, int tryCnt, string esn, string name,
                       string version,
                       string insMod,  // instal mode
                       string channel)
    : id(id),
      addr(addr),
      tryCnt(tryCnt),
      esn(esn),
      name(name),
      version(version),
      insMod(insMod),
      channel(channel) {}
}  // namespace biz
}  // namespace xassets