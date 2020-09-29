

#include <XAssets/Biz/AssetsManager.h>

namespace xassets {

namespace biz {

AssetsManager::AssetsManager() {}

AssetsManager::~AssetsManager() {}
AssetsManager& AssetsManager::GetInstance() {
  static AssetsManager mng;
  return mng;
}
}  // namespace biz
}  // namespace xassets