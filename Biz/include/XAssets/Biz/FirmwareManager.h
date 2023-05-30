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
  char tmpBuffer[10][256];
  int fileSize;
  const int FrameSize[10] = {
      0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 80, 80,
  };
  int frameNum[10] = {0};
  int frameIndex[10] = {0};
  char fileType = 0x01;

  vector<string> upgradeSN;
  uint16_t version;

 public:
  static FirmwareManager& GetInstance();
  int Reload();

  int Upgrade(vector<string>& esns);
  std::tuple<int, int, int> UpgradeSts();
  tuple<char*, int> GetBegin(int index);
  tuple<char*, int> GetData(int index);
  tuple<char*, int> GetFinish(int index);
  tuple<char*, int> GetActive(int index);
  uint16_t GetVersion() { return version; };
  uint8_t GetFileType() { return (uint8_t)fileType; };
};
}  // namespace biz
}  // namespace xassets
