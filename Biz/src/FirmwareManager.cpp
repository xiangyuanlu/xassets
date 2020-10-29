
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
  frameIndex = 0;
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

tuple<char*, int> FirmwareManager::GetBegin() {
  tmpBuffer[0] = 7;
  tmpBuffer[1] = 0x01;
  tmpBuffer[2] = fileType;
  tmpBuffer[3] = (fileSize >> 24) & 0xff;
  tmpBuffer[4] = (fileSize >> 16) & 0xff;
  tmpBuffer[5] = (fileSize >> 8) & 0xff;
  tmpBuffer[6] = (fileSize >> 0) & 0xff;
  tmpBuffer[7] = FrameSize;

  frameIndex = 0;
  return {tmpBuffer, 8};
}
tuple<char*, int> FirmwareManager::GetData() {
  if (frameIndex >= frameNum) {
    return {nullptr, 0};
  }
  int fz = FrameSize;
  if (FrameSize * (frameIndex + 1) > fileSize) {
    fz = fileSize - (FrameSize * frameIndex);
  }
  tmpBuffer[0] = 5 + fz;
  tmpBuffer[1] = 0x02;
  tmpBuffer[2] = fileType;
  tmpBuffer[3] = (frameIndex >> 8) & 0xff;
  tmpBuffer[4] = (frameIndex >> 0) & 0xff;

  tmpBuffer[5] = fz;

  for (int i = 0; i < fz; i++) {
    tmpBuffer[6 + i] = buffer[frameIndex * FrameSize + i];
  }
  frameIndex++;
  return {tmpBuffer, 6 + fz};
}
tuple<char*, int> FirmwareManager::GetFinish() {
  tmpBuffer[0] = 4;
  tmpBuffer[1] = 0x03;
  tmpBuffer[2] = fileType;
  tmpBuffer[3] = 0;  // crc??
  tmpBuffer[4] = 0;
  return {tmpBuffer, 5};
}
tuple<char*, int> FirmwareManager::GetActive() {
  tmpBuffer[0] = 2;
  tmpBuffer[1] = 0x04;
  tmpBuffer[2] = fileType;
  return {tmpBuffer, 3};
}
}  // namespace biz
}  // namespace xassets
