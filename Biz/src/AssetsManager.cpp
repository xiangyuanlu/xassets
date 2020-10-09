
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Config/ConfigPort.h>

using namespace xassets::biz::transfer;
using namespace xassets::config;
namespace xassets {

namespace biz {

AssetsManager::AssetsManager() {
  // channel = new PairChannel("/dev/ttyV2", "");

  // channel->Start();

  ConfigPort& cfgPt = ConfigPort::GetInstance();
}

AssetsManager::~AssetsManager() {}
AssetsManager& AssetsManager::GetInstance() {
  static AssetsManager mng;
  return mng;
}
}  // namespace biz
}  // namespace xassets