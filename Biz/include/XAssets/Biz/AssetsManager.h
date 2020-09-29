#pragma once

namespace xassets {
namespace biz {

class AssetsManager {
 public:
  static AssetsManager& GetInstance();

 private:
  AssetsManager();
  ~AssetsManager();
  AssetsManager(const AssetsManager&) = delete;
  AssetsManager& operator=(const AssetsManager&) = delete;
};
}  // namespace biz
}  // namespace xassets