
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/FirmwareManager.h>
#include <XAssets/Config/ConfigGlobal.h>

#include <fstream>

using namespace std;
using namespace xassets::config;

namespace xassets {
namespace biz {
FirmwareManager::FirmwareManager() {}
FirmwareManager::~FirmwareManager() {}
FirmwareManager& FirmwareManager::GetInstance() {
  static FirmwareManager firm;
  return firm;
}

int FirmwareManager::Reload() {
  auto& cfgGbl = ConfigGlobal::GetInstance();

  std::ifstream file(cfgGbl.GetUploadPath() + "/strip.firm",
                     std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    return -1;
  }
  frameNum = 0;
  for (int i = 0; i < sizeof(frameIndex) / sizeof(frameIndex[0]); i++) {
    frameIndex[i] = 0;
  }

  std::streamsize size = file.tellg();
  if (size > 128 * 1024) {
    size = 128 * 1024;
  }
  file.seekg(0, std::ios::beg);

  if (file.read(buffer, size)) {
    fileSize = size;
    frameNum = fileSize / FrameSize;
    if ((fileSize % FrameSize) > 0) {
      frameNum++;
    }

    return 0;
  }
  return -2;
}

int FirmwareManager::Upgrade(vector<string>& esns) {
  upgradeSN = esns;

  for (auto esn : upgradeSN) {
    auto strip = AssetsManager::GetInstance().GetStrip(string(esn));
    if (strip != nullptr) {
      strip->Upgrade(1);
    }
  }
  return 0;
}

std::tuple<int, int, int> FirmwareManager::UpgradeSts() {
  int total = 0;
  int process = 0;

  int okNum = 0;
  int failNum = 0;

  for (auto esn : upgradeSN) {
    auto strip = AssetsManager::GetInstance().GetStrip(string(esn));
    if (strip != nullptr) {
      // strip->Upgrade(1);
      total += frameNum;
      auto sts = strip->Upgrade(-1);

      if (sts < 0) {
        failNum++;
      } else if (sts == 0) {
        okNum++;
      }
      process += ((sts <= 0) ? frameNum : sts);
    }
  }
  if (process >= total) return {100, okNum, failNum};
  return {100 * process / total, okNum, failNum};
}

tuple<char*, int> FirmwareManager::GetBegin(int index) {
  tmpBuffer[index][0] = 7;
  tmpBuffer[index][1] = 0x01;
  tmpBuffer[index][2] = fileType;
  tmpBuffer[index][3] = (fileSize >> 24) & 0xff;
  tmpBuffer[index][4] = (fileSize >> 16) & 0xff;
  tmpBuffer[index][5] = (fileSize >> 8) & 0xff;
  tmpBuffer[index][6] = (fileSize >> 0) & 0xff;
  tmpBuffer[index][7] = FrameSize;

  frameIndex[index] = 0;
  return {tmpBuffer[index], 8};
}
tuple<char*, int> FirmwareManager::GetData(int index) {
  if (frameIndex[index] >= frameNum) {
    return {nullptr, 0};
  }
  int fz = FrameSize;
  if (FrameSize * (frameIndex[index] + 1) > fileSize) {
    fz = fileSize - (FrameSize * frameIndex[index]);
  }
  tmpBuffer[index][0] = 5 + fz;
  tmpBuffer[index][1] = 0x02;
  tmpBuffer[index][2] = fileType;
  tmpBuffer[index][3] = (frameIndex[index] >> 8) & 0xff;
  tmpBuffer[index][4] = (frameIndex[index] >> 0) & 0xff;

  tmpBuffer[index][5] = fz;

  for (int i = 0; i < fz; i++) {
    tmpBuffer[index][6 + i] = buffer[frameIndex[index] * FrameSize + i];
  }
  frameIndex[index]++;
  return {tmpBuffer[index], 6 + fz};
}
tuple<char*, int> FirmwareManager::GetFinish(int index) {
  tmpBuffer[index][0] = 4;
  tmpBuffer[index][1] = 0x03;
  tmpBuffer[index][2] = fileType;
  tmpBuffer[index][3] = 0;  // crc??
  tmpBuffer[index][4] = 0;
  return {tmpBuffer[index], 5};
}
tuple<char*, int> FirmwareManager::GetActive(int index) {
  tmpBuffer[index][0] = 2;
  tmpBuffer[index][1] = 0x04;
  tmpBuffer[index][2] = fileType;
  return {tmpBuffer[index], 3};
}
}  // namespace biz
}  // namespace xassets
