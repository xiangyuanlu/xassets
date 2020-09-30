
#include "XAssets/Util/CRC16.h"

namespace xassets {
namespace util {

uint16_t CRC16::crcTable[16] = {0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5,
                                0x60c6, 0x70e7, 0x8108, 0x9129, 0xa14a, 0xb16b,
                                0xc18c, 0xd1ad, 0xe1ce, 0xf1ef};
uint16_t CRC16::ComputeCRC(const uint8_t* buffer, int length) {
  uint16_t crc;
  unsigned char da;
  uint8_t* array = (uint8_t*)buffer;
  crc = 0;
  while (length-- != 0) {
    da = ((unsigned char)(crc / 256)) / 16;
    crc <<= 4;
    crc ^= crcTable[da ^ (*array / 16)];
    da = ((unsigned char)(crc / 256)) / 16;
    crc <<= 4;
    crc ^= crcTable[da ^ (*array & 0x0f)];
    array++;
  }
  return crc;
}

}  // namespace util
}  // namespace xassets
