
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Config/ConfigZigbee.h>
#include <XAssets/Util/CRC16.h>
#include <spdlog/spdlog.h>

#include <array>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::util;
namespace xassets {

namespace biz {
namespace transfer {

ZigbeeChannel::ZigbeeChannel(std::string master) {
  if (master != "") {
    auto pt = PortManager::GetInstance().GetPort(master);

    serialPort = std::get<0>(pt);
    portID = std::get<1>(pt);
    auto& cfgGpio = xassets::config::ConfigGpio::GetInstance();
    if (master == "COM9") {
      cfgGpio.OUT("SW1", 0);
    } else if (master == "COM10") {
      cfgGpio.OUT("SW2", 0);
    }
    std::thread trdMaster(&ZigbeeChannel::recvLoop, this);
    threadIDs.push_back(trdMaster.native_handle());
    trdMaster.detach();
    std::thread trdWork(&ZigbeeChannel::workLoop, this);
    threadIDs.push_back(trdWork.native_handle());
    trdWork.detach();
  }
}
ZigbeeChannel::~ZigbeeChannel() {
  for (auto handle : threadIDs) {
    pthread_cancel(handle);
  }

  std::this_thread::sleep_for(200ms);  // must sleep
}

int ZigbeeChannel::Start() {
  if (running <= 0) {
    serialPort->SetBaudRate(115200);
    serialPort->Open();
  }

  running = 1;
  return 0;
}
int ZigbeeChannel::Stop() { return 0; }

int ZigbeeChannel::Match(const string& com1, const string& com2) { return 2; }

string ZigbeeChannel::ID() {
  return std::to_string(portID + 1) + "-" + std::to_string(portID + 1);
}
tuple<string, string, string> ZigbeeChannel::PortInfo() { return {"", "", ""}; }
shared_ptr<Response> ZigbeeChannel::Query(int addr, int cmd, int reg, int num) {
  auto req = make_shared<Request>(addr, cmd, reg, num, true);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", "ss",
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);

  if (addr >= 0 && addr < MaxStripNum) {
    std::unique_lock<mutex> lk(mtxReq);
    reqs[addr] = req;
  }

  auto resp = req->Wait(500);

  return resp;
}
shared_ptr<Request> ZigbeeChannel::QueryAsync(int addr, int cmd, int reg,
                                              int num) {
  return nullptr;
}
shared_ptr<Request> ZigbeeChannel::QueryAsync(int addr, int cmd, char* args,
                                              int len) {
  return nullptr;
}
shared_ptr<Response> ZigbeeChannel::Set(int addr, int cmd, char* args,
                                        int len) {
  return nullptr;
}
shared_ptr<Request> ZigbeeChannel::SetAsync(int addr, int cmd, int reg, int num,
                                            const char* buffer, int len) {
  return nullptr;
}

shared_ptr<Response> ZigbeeChannel::Query(int mod, char* args, int length,
                                          int to) {
  auto req = make_shared<Request>(mod, args, length);

  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", portID,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPort->Write(req->frm, req->frmLen);

  int cmdIdx = args[0] - 0xd0;

  if (mod == 1) {
    if (cmdIdx >= 0 &&
        cmdIdx < sizeof(reqsZigbeeTemp) / sizeof(reqsZigbeeTemp[0])) {
      std::unique_lock<mutex> lk(mtxReq);
      reqsZigbeeTemp[cmdIdx] = req;
    }
  } else if (mod == 2) {
    if (cmdIdx >= 0 &&
        cmdIdx < sizeof(reqsZigbeePerm) / sizeof(reqsZigbeePerm[0])) {
      std::unique_lock<mutex> lk(mtxReq);
      reqsZigbeePerm[cmdIdx] = req;
    }
  }

  auto resp = req->Wait(to);

  return resp;
}
void ZigbeeChannel::recvLoop() {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  int frmType = -1;

  char expect1Len[] = {
      0, 5, 5, 5, 7, 7, 7, 8, 0, 5, 7, 5, 5,
  };  // d0 d1,d2
  char expect2Len[] = {
      0, 74, 5, 0, 13, 74, 7, 0, 0, 0, 9, 0, 7, 7, 8, 7, 0, 8,
  };

  for (;;) {
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    int length = serialPort->Read(buffer, 128);

    if (length <= 0) {
      frmLen = 0;
      frmType = -1;
      continue;
    }

    for (int i = 0; i < length; i++) {
      frm[frmLen++] = buffer[i];

      if (frmLen == 3) {
        if ((frm[0] == 0xde) && (frm[1] == 0xdf) && (frm[2] == 0xef)) {
          frmType = 1;
        } else if ((frm[0] == 0xab) && (frm[1] == 0xbc) && (frm[2] == 0xcd)) {
          frmType = 2;
        } else {
          frmType = 0;
        }
      }

      if (frmLen >= sizeof(frm)) {
        frmLen = 0;
        frmType = -1;
      }
    }

    if (frmLen >= 5) {
      if (frmType == 0) {
        auto crc =
            util::CRC16::ComputeCRC((const uint8_t*)(frm) + 2, frmLen - 4);

        if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
            (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
          int zigAddr = ((int)(frm[0]) << 8) | frm[1];

          if (zigAddr >= 0 && zigAddr < MaxStripNum) {
            std::unique_lock<mutex> lk(mtxReq);
            if (reqs[zigAddr] != nullptr) {
              reqs[zigAddr]->Ack(frm, frmLen);
            }
          }
          frmLen = 0;
          frmType = -1;
        }
      } else if (frmType == 1) {
        int cmdIdx = frm[3] - 0xd0;
        int expLen = 0;
        if (cmdIdx >= 0 &&
            cmdIdx < sizeof(expect1Len) / sizeof(expect1Len[0])) {
          expLen = expect1Len[cmdIdx];
        }

        if (frmLen >= expLen) {
          std::unique_lock<mutex> lk(mtxReq);
          if (cmdIdx >= 0 &&
              cmdIdx < sizeof(reqsZigbeeTemp) / sizeof(reqsZigbeeTemp[0])) {
            if (reqsZigbeeTemp[cmdIdx] != nullptr) {
              reqsZigbeeTemp[cmdIdx]->Ack(frm, frmLen);
            }
          }
          frmLen = 0;
          frmType = -1;
        }
      } else if (frmType == 2) {
        int cmdIdx = frm[3] - 0xd0;
        int expLen = 0;
        if (cmdIdx >= 0 &&
            cmdIdx < sizeof(expect2Len) / sizeof(expect2Len[0])) {
          expLen = expect2Len[cmdIdx];
        }

        if (frmLen >= expLen) {
          std::unique_lock<mutex> lk(mtxReq);
          if (cmdIdx >= 0 &&
              cmdIdx < sizeof(reqsZigbeePerm) / sizeof(reqsZigbeePerm[0])) {
            if (reqsZigbeePerm[cmdIdx] != nullptr) {
              reqsZigbeePerm[cmdIdx]->Ack(frm, frmLen);
            }
          }
          frmLen = 0;
          frmType = -1;
        }
      }
    }
  }
}

void ZigbeeChannel::workLoop() {
  int baudList[] = {115200, 57600, 38400, 19200, 9600};
  int baudIndex = 0;
  bool paramOK = false;

  char args[128];
  auto& cfgZig = ConfigZigbee::GetInstance();
  for (;;) {
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    while (!paramOK) {
      serialPort->SetBaudRate(baudList[baudIndex]);

      args[0] = 0xd1;
      auto resp = Query(2, args, 1);

      if (resp != nullptr) {
        std::cout << resp->Dump() << std::endl;

        char argsDev[65];
        resp->GetBytes(4, argsDev, 65);
        memcpy((char*)(args) + 3, argsDev, 65);

        string devName = cfgZig.GetDevName();
        for (int i = 0; i < 16; i++) {
          if (i < devName.length()) {
            args[3 + i] = devName[i];
          } else {
            args[3 + i] = 0;
          }
        }

        args[3 + 32] = cfgZig.GetZigbeeMode();
        args[3 + 33] = cfgZig.GetZigbeeChannel();

        auto panID = cfgZig.GetZigbeePanID();
        args[3 + 34] = (panID >> 8) & 0xff;
        args[3 + 35] = (panID >> 0) & 0xff;
        auto addr = cfgZig.GetZigbeeAddr();
        args[3 + 36] = (addr >> 8) & 0xff;
        args[3 + 37] = (addr >> 0) & 0xff;
        args[3 + 46] = 0x20;  // dst addr
        args[3 + 47] = 0x02;
        args[3 + 57] = cfgZig.GetPowerLevel();
        args[3 + 58] = cfgZig.GetTryNum();
        args[3 + 59] = cfgZig.GetTryInterval();

        int baudList[] = {2400, 4800, 9600, 19200, 38400, 57600, 115200};
        int baudrate = cfgZig.GetSerialRate();
        int baudMod = 7;
        for (int i = 0; i < 7; i++) {
          if (baudrate == baudList[i]) {
            baudMod = i + 1;
            break;
          }
        }

        args[3 + 60] = baudMod;
        args[3 + 61] = 8;
        args[3 + 62] = 1;
        args[3 + 63] = 0;
        args[3 + 64] = 0;

        if (memcmp((char*)(args) + 3, argsDev, 65)) {
          // set local param
          args[0] = 0xd6;
          args[1] = argsDev[36];
          args[2] = argsDev[37];

          resp = Query(2, args, 68);
          if (resp != nullptr) {
            std::cout << resp->Dump() << std::endl;

            args[0] = 0xD9;
            args[1] = argsDev[36];
            args[2] = argsDev[37];
            args[3] = 0x00;
            args[4] = 0x03;

            Query(2, args, 5);  // reset
          }
        } else {
          args[0] = 0xdc;
          args[1] = (char)((addr >> 8) & 0xff);
          args[2] = (char)((addr >> 0) & 0xff);
          args[3] = 0x01;

          resp = Query(2, args, 4);

          if (resp != nullptr) {
            std::cout << resp->Dump() << std::endl;
            args[0] = 0xdd;
            args[1] = (char)((addr >> 8) & 0xff);
            args[2] = (char)((addr >> 0) & 0xff);
            args[3] = 0x01;
            resp = Query(2, args, 4);

            if (resp != nullptr) {
              std::cout << resp->Dump() << std::endl;
              args[0] = 0xd9;
              args[1] = (char)((addr >> 8) & 0xff);
              args[2] = (char)((addr >> 0) & 0xff);
              args[3] = 0x00;
              args[4] = 0x03;

              Query(2, args, 5);  // reset
              paramOK = true;
            }
          }
        }
      } else {
        baudIndex++;
        if (baudIndex >= sizeof(baudList) / sizeof(baudList[0])) {
          baudIndex = 0;
        }
      }
    }

    std::this_thread::sleep_for(2s);

    args[0] = 0xd1;
    args[1] = 26;  // switch to channel 26

    auto resp = Query(1, args, 2);

    if (resp == nullptr) {
      continue;
    }
    std::cout << resp->Dump() << std::endl;
    // search node
    args[0] = 0xd4;
    resp = Query(2, args, 1, 2000);
    if (resp == nullptr) {
      continue;
    }
    std::cout << resp->Dump() << std::endl;

    // get node param
    args[0] = 0xd5;
    resp->GetBytes(10, &args[0] + 1, 2);

    resp = Query(2, args, 3);
    if (resp == nullptr) {
      continue;
    }
    resp->GetBytes(4, &args[0] + 3, 65);

    std::cout << resp->Dump() << std::endl;

    // set remote param
    args[0] = 0xd6;
    string devName = cfgZig.GetDevName();
    for (int i = 0; i < 16; i++) {
      if (i < devName.length()) {
        args[3 + i] = devName[i];
      } else {
        args[3 + i] = 0;
      }
    }

    args[3 + 32] = cfgZig.GetZigbeeMode();
    args[3 + 33] = cfgZig.GetZigbeeChannel();

    auto panID = cfgZig.GetZigbeePanID();
    args[3 + 34] = (panID >> 8) & 0xff;
    args[3 + 35] = (panID >> 0) & 0xff;
    auto addr = 1;
    args[3 + 36] = (addr >> 8) & 0xff;
    args[3 + 37] = (addr >> 0) & 0xff;
    args[3 + 46] = 0x20;  // dst addr
    args[3 + 47] = 0x02;
    args[3 + 57] = cfgZig.GetPowerLevel();
    args[3 + 58] = cfgZig.GetTryNum();
    args[3 + 59] = cfgZig.GetTryInterval();

    args[3 + 60] = 7;  // 115200
    args[3 + 61] = 8;
    args[3 + 62] = 1;
    args[3 + 63] = 0;
    args[3 + 64] = 0;

    resp = Query(2, args, 68);
    if (resp == nullptr) {
      continue;
    }
    std::cout << resp->Dump() << std::endl;

    args[0] = 0xD9;
    args[3] = 0x00;
    args[4] = 0x03;

    Query(2, args, 5);  // reset

    // set channel

    args[0] = 0xd1;
    args[1] = cfgZig.GetZigbeeChannel();  // switch to work channel

    resp = Query(1, args, 2);

    if (resp == nullptr) {
      continue;
    }

    std::this_thread::sleep_for(10s);
  }
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets