#pragma once

#include <XAssets/Biz/Transfer/Channel.h>

#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "AssetStrip.h"

using namespace xassets::biz::transfer;
using namespace std;
namespace xassets {
namespace biz {

class AssetsManager {
 public:
  static AssetsManager& GetInstance();

 public:
  vector<shared_ptr<AssetStrip>> GetStrips();

  int AddStrip(int master, int slave, int addr);

 private:
  mutex mtxChannel;
  std::map<string, shared_ptr<Channel>> mapChannel;

  mutex mtxStrip;

  std::map<string, shared_ptr<AssetStrip>> mapStrip;

 private:
  AssetsManager();
  ~AssetsManager();
  AssetsManager(const AssetsManager&) = delete;
  AssetsManager& operator=(const AssetsManager&) = delete;
};
}  // namespace biz
}  // namespace xassets