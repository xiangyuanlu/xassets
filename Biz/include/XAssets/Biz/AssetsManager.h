#pragma once

#include <XAssets/Biz/Transfer/Channel.h>

#include <map>
#include <memory>

using namespace xassets::biz::transfer;
using namespace std;
namespace xassets {
namespace biz {

class AssetsManager {
 public:
  static AssetsManager& GetInstance();

 private:
  std::map<string, shared_ptr<Channel>> mapChannel;

 private:
  AssetsManager();
  ~AssetsManager();
  AssetsManager(const AssetsManager&) = delete;
  AssetsManager& operator=(const AssetsManager&) = delete;
};
}  // namespace biz
}  // namespace xassets