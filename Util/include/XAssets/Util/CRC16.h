
#pragma once

#include <string>

using namespace std;
namespace xassets {

namespace util {

class CRC16 {
 public:
  static uint16_t ComputeCRC(const uint8_t* buffer, int length);

 private:
  static uint16_t crcTable[256];
};
}  // namespace util
}  // namespace xassets
