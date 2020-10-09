#pragma once

#include <XAssets/Biz/Transfer/Channel.h>

#include <memory>

using namespace xassets::biz::transfer;

namespace xassets {
namespace biz {

class AssetsManager {
 public:
  static AssetsManager& GetInstance();

 private:
  Channel* channel;

 private:
  AssetsManager();
  ~AssetsManager();
  AssetsManager(const AssetsManager&) = delete;
  AssetsManager& operator=(const AssetsManager&) = delete;
};
}  // namespace biz
}  // namespace xassets