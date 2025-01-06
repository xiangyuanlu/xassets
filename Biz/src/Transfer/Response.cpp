#include <XAssets/Biz/Transfer/Response.h>
#include <memory.h>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <vector>
namespace xassets {
namespace biz {

namespace transfer {

Response::Response(char* frm, int len) {
  frame = new char[len];

  memcpy(frame, frm, len);
  length = len;
}
Response::~Response() {
  if (frame != nullptr) {
    delete[] frame;
  }
}

int Response::SplitData() {
  std::vector<char> buff;
  int bad_c = 0;
  for (int i = 0; i < length - 2;) {
    if (0x7f == frame[i] && 0xff == frame[i + 1]) {
      i += 2;
      bad_c += 2;
    } else {
      buff.push_back(frame[i]);
      i += 1;
    }
  }
  //修正lenght,减去非法长度
  length = length - bad_c;
  if (buff.size() >= 3) {
    buff[2] = length;
  }

  for (int i = 0; i < buff.size(); i++) {
    frame[i] = buff[i];
  }

  return 0;
}

bool Response::OK() {
  if ((frame[1] & 0x80) != 0) return false;
  return true;
}
int Response::GetDataLen() { return frame[2]; }
string Response::Dump() {
  std::stringstream ss;
  ss << std::setfill('0') << std::hex;
  for (int i = 0; i < length; i++) {
    ss << std::setw(2) << static_cast<unsigned>((unsigned char)frame[i]) << " ";
  }
  return ss.str();
}

int Response::GetUint16(int index) {
  if ((frame[1] & 0x80) != 0) return -1;
  if (index * 2 >= frame[2]) {
    return -1;
  }
  return ((unsigned)(frame[3 + index * 2]) << 8) |
         (unsigned)(frame[4 + index * 2]);
}

string Response::GetCString() {
  if ((frame[1] & 0x80) != 0) return "";
  int cnt = frame[2];
  char prev = 0;
  int num = 0;

  if(length > 3 && 0x01 == frame[3]) {     //compress_type, 01号压缩方法
      char *cbuf = new char[length];
      int count = 0;
      for (int i = 0; i < cnt; i++) {
        if(0 == ((frame[i+4] & 0xF0) >> 4)){
          break;
        }
        cbuf[count++] = ((frame[i+4] & 0xF0) >> 4) -1 + '0';// 4 = haad3 + compress_type1
        if(0 == (frame[i+4] & 0x0F)){
          break;
        }
        cbuf[count++] = (frame[i+4] & 0x0F) -1 + '0';// 4 = haad3 + compress_type1
      }
      return string(cbuf, count);
  }
  else{
    for (int i = 0; i < cnt / 2; i++) {
      prev = frame[3 + i * 2];
      frame[3 + i * 2] = frame[4 + i * 2];
      frame[4 + i * 2] = prev;
    }
    for (int i = 0; i < cnt; i++) {
      if (3 + i >= length) {
        break;
      }
      if (frame[3 + i] == 0) {
        break;
      }
      if (frame[3 + i] < 33 || frame[3 + i] > 125) {
        frame[3 + i] = '0';
      }
      num++;
    }

    if (num == 0) return "";
    return string(frame + 3, num);
  }
}

int Response::GetBytes(int offset, char* buffer, int length) {
  if(length > frame[2]) return 0;
  for (int i = 0; i < length; i++) {
    buffer[i] = frame[offset + i];
  }
  return length;
}

string Response::GetString() {
  if ((frame[1] & 0x80) != 0) return "";
  frame[3 + frame[2]] = '\0';
  int cnt = frame[2] >> 1;
  for (int i = 0; i < cnt; i++) {
    char t = frame[3 + i * 2 + 1];
    frame[3 + i * 2 + 1] = frame[3 + i * 2] & 0x7f;
    frame[3 + i * 2] = t & 0x7f;
  }
  return string(frame + 3, frame[2]);
}
string Response::GetString(int index) {
  if ((frame[1] & 0x80) != 0) return "";
  frame[3 + frame[2]] = '\0';
  int cnt = GetUint16(3);
  // for (int i = 0; i < cnt; i++) {
  //  char t = frame[3 + index + i];
  //  frame[3 + index + i] = t & 0x7f;
  //}
  return string(frame + 3 + index, cnt);
}
int Response::GetBit(int index) {
  if ((frame[1] & 0x80) != 0) return -1;

  int byteIndex = index >> 3;

  if (byteIndex >= frame[2]) return -2;

  int bitIndex = index & 0x07;

  return (frame[3 + byteIndex] >> (bitIndex)) & 0x01;
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets