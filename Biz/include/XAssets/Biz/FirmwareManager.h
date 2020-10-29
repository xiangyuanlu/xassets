#pragma once

#include <tuple>
#include <vector>
using namespace std;

namespace xassets {
namespace biz {

class FirmwareManager {
 private:
  FirmwareManager();
  ~FirmwareManager();
  FirmwareManager(const FirmwareManager&) = delete;
  FirmwareManager& operator=(const FirmwareManager&) = delete;

 private:
  char buffer[128 * 1024];
  char tmpBuffer[256];
  int fileSize;
  const int FrameSize = 0xe0;
  int frameNum = 0;
  int frameIndex = 0;
  char fileType = 0x01;

  vector<string> upgradeSN;

 public:
  static FirmwareManager& GetInstance();
  int Reload();

  int Upgrade(vector<string>& esns);
  std::tuple<int,int,int> UpgradeSts();
  tuple<char*, int> GetBegin();
  tuple<char*, int> GetData();
  tuple<char*, int> GetFinish();
  tuple<char*, int> GetActive();
};
}  // namespace biz
}  // namespace xassets
