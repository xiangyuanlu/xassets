#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Util/CRC16.h>

#include <iomanip>
#include <sstream>
namespace xassets {

namespace biz {
namespace transfer {

string Request::Dump() {
  std::stringstream ss;
  ss << std::setfill('0') << std::hex;
  for (int i = 0; i < frmLen; i++) {
    ss << std::setw(2) << static_cast<unsigned>((unsigned char)frm[i]) << " ";
  }
  return ss.str();
}

Request::Request(char addr, char cmd, int reg, int num, bool zigbee)
    : address(addr),funcCode(cmd) {
  if (zigbee) {
    frm = new char[8 + 2];
    frmLen = 10;

    frm[0] = 0x00;
    frm[1] = addr;
    frm[2] = 0xfe;
    frm[3] = cmd;
    frm[4] = (reg >> 8) & 0xff;
    frm[5] = (reg >> 0) & 0xff;
    frm[6] = (num >> 8) & 0xff;
    frm[7] = (num >> 0) & 0xff;

    auto crc = util::CRC16::ComputeCRC((const uint8_t *)frm + 2, 6);

    frm[8] = (crc >> 0) & 0xff;
    frm[9] = (crc >> 8) & 0xff;
  } else {
    frm = new char[8];
    frmLen = 8;
    frm[0] = addr;
    frm[1] = cmd;
    frm[2] = (reg >> 8) & 0xff;
    frm[3] = (reg >> 0) & 0xff;
    frm[4] = (num >> 8) & 0xff;
    frm[5] = (num >> 0) & 0xff;

    auto crc = util::CRC16::ComputeCRC((const uint8_t *)frm, 6);

    frm[6] = (crc >> 0) & 0xff;
    frm[7] = (crc >> 8) & 0xff;
  }
}

Request::Request(char addr, char cmd, const char *args, int length, bool zigbee)
    : address(addr),funcCode(cmd) {
  if (zigbee) {
    frm = new char[6 + length];
    frmLen = 6 + length;
    frm[0] = 0x00;
    frm[1] = addr;
    frm[2] = 0xfe;
    frm[3] = cmd;
    for (int i = 0; i < length; i++) {
      frm[4 + i] = args[i];
    }

    auto crc = util::CRC16::ComputeCRC((const uint8_t *)frm + 2, 2 + length);

    frm[4 + length] = (crc >> 0) & 0xff;
    frm[5 + length] = (crc >> 8) & 0xff;
  } else {
    frm = new char[4 + length];
    frmLen = 4 + length;
    frm[0] = addr;
    frm[1] = cmd;
    for (int i = 0; i < length; i++) {
      frm[2 + i] = args[i];
    }

    auto crc = util::CRC16::ComputeCRC((const uint8_t *)frm, 2 + length);

    frm[2 + length] = (crc >> 0) & 0xff;
    frm[3 + length] = (crc >> 8) & 0xff;
  }
}

Request::Request(char addr, char cmd, int reg, int num, const char *args,
                 int len, bool zigbee)
    : address(addr),funcCode(cmd) {
  if (zigbee) {
    frmLen = 2 + 9 + len;
    frm = new char[frmLen];

    frm[0] = 0x00;
    frm[1] = addr;
    frm[2] = 0xfe;
    frm[3] = cmd;

    frm[4] = (reg >> 8) & 0xff;
    frm[5] = (reg >> 0) & 0xff;
    frm[6] = (num >> 8) & 0xff;
    frm[7] = (num >> 0) & 0xff;
    frm[8] = len;
    for (int i = 0; i < len; i++) {
      frm[9 + i] = args[i];
    }
    auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm + 2), 7 + len);
    frm[9 + len] = (crc >> 0) & 0xff;
    frm[10 + len] = (crc >> 8) & 0xff;
  } else {
    frmLen = 9 + len;
    frm = new char[frmLen];

    frm[0] = addr;
    frm[1] = cmd;
    frm[2] = (reg >> 8) & 0xff;
    frm[3] = (reg >> 0) & 0xff;
    frm[4] = (num >> 8) & 0xff;
    frm[5] = (num >> 0) & 0xff;
    frm[6] = len;
    for (int i = 0; i < len; i++) {
      frm[7 + i] = args[i];
    }
    auto crc = util::CRC16::ComputeCRC((const uint8_t *)frm, 7 + len);
    frm[7 + len] = (crc >> 0) & 0xff;
    frm[8 + len] = (crc >> 8) & 0xff;
  }
}

Request::Request(char mode, const char *args, int length) {
  if (mode == 1) {
    frmLen = 3 + length;
    frm = new char[frmLen];
    // DE DF EF
    frm[0] = 0xde;
    frm[1] = 0xdf;
    frm[2] = 0xef;

    for (int i = 0; i < length; i++) {
      frm[3 + i] = args[i];
    }
  } else if (mode == 2) {
    frmLen = 4 + length;
    frm = new char[frmLen];
    // DE DF EF
    frm[0] = 0xab;
    frm[1] = 0xbc;
    frm[2] = 0xcd;

    for (int i = 0; i < length; i++) {
      frm[3 + i] = args[i];
    }
    frm[frmLen - 1] = 0xaa;
  }
}

shared_ptr<Response> Request::Wait(int to) {
  std::unique_lock<std::mutex> lk(mtx);

  cond.wait_for(lk, to * 1ms, [this] { return resp != nullptr; });

  return resp;
}

Request::~Request() {
  if (frm != nullptr) {
    delete[] frm;
  }
}

int Request::Address() { return address; }


int Request::FuncCode(){
    return funcCode;
}
void Request::Ack(char *frm, int num) {
  std::lock_guard<std::mutex> lk(mtx);
  resp = make_shared<Response>(frm, num);

  cond.notify_all();
}
}  // namespace transfer

// namespace transfer
}  // namespace biz
}  // namespace xassets