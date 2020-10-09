

#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>

using namespace xassets::biz::transfer;

namespace xassets {

namespace biz {

AssetsManager::AssetsManager() {
  channel = new PairChannel("/dev/ttyV2", "");

  channel->Start();
}

AssetsManager::~AssetsManager() {}
AssetsManager& AssetsManager::GetInstance() {
  static AssetsManager mng;
  return mng;
}
}  // namespace biz
}  // namespace xassets