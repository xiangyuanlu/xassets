
#include <XAssets/North/NorthManager.h>

namespace xassets {
namespace north {

NorthManager::NorthManager() {
  keMqtt = make_shared<KEMQTT>("127.0.0.1", 1888);
}

NorthManager::~NorthManager() {}
NorthManager& NorthManager::GetInstance() {
  static NorthManager mng;
  return mng;
}
}  // namespace north

}  // namespace xassets