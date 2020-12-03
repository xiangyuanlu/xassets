
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Config/ConfigGpio.h>
#include <spdlog/spdlog.h>

#include <array>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"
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

int ZigbeeChannel::Match(const string& com1, const string& com2) { return 0; }

string ZigbeeChannel::ID() {
  return std::to_string(portID + 1) + "-" + std::to_string(portID + 1);
}
tuple<string, string, string> ZigbeeChannel::PortInfo() { return {"", "", ""}; }
shared_ptr<Response> ZigbeeChannel::Query(int addr, int cmd, int reg, int num) {
  return nullptr;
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

shared_ptr<Response> ZigbeeChannel::Query(int mod, char* args, int length) {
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
      reqsZigbeeTemp[cmdIdx] = req;
    }
  } else if (mod == 2) {
    if (cmdIdx >= 0 &&
        cmdIdx < sizeof(reqsZigbeePerm) / sizeof(reqsZigbeePerm[0])) {
      reqsZigbeePerm[cmdIdx] = req;
    }
  }

  auto resp = req->Wait(500);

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
      } else if (frmLen > 3) {
        if (frmType == 1) {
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
            break;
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
            break;
          }
        } else {
        }
      }
      if (frmLen >= sizeof(frm)) {
        frmLen = 0;
        frmType = -1;
      }
    }
  }
}

void ZigbeeChannel::workLoop() {
  int baudList[] = {115200, 57600, 38400, 19200, 9600};
  int baudIndex = 0;
  for (;;) {
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    for (;;) {
      serialPort->SetBaudRate(baudList[baudIndex]);

      char args[] = {0xd1};
      auto resp = Query(2, args, sizeof(args));

      if (resp != nullptr) {
        std::cout << resp->Dump() << std::endl;
        break;
      }

      baudIndex++;
      if (baudIndex >= sizeof(baudList) / sizeof(baudList[0])) {
        baudIndex = 0;
      }
    }

    std::this_thread::sleep_for(2s);
  }
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets