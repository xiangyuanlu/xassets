

#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Util/CRC16.h>
#include <spdlog/spdlog.h>

#include <array>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::config;
using namespace std;
using defer = std::shared_ptr<void>;
namespace xassets {
namespace biz {
namespace transfer {

PairChannel::PairChannel(const string &master, const string &slave) {
  for (int i = 0; i < 256; i++) {
    portNice[i] = 0;
  }
  port1 = master;
  port2 = slave;

  int id1 = -1;
  int id2 = -1;
  running = -1;
  reqRealtime = nullptr;
  if (master != "") {
    auto pt = PortManager::GetInstance().GetPort(master);

    serialPorts[0] = std::get<0>(pt);
    id1 = std::get<1>(pt);
    thread trdMaster(&PairChannel::recvLoop, this, 0);
    vcTrdHandle.push_back(trdMaster.native_handle());
    trdMaster.detach();
  }
  if (slave != "") {
    auto pt = PortManager::GetInstance().GetPort(slave);

    serialPorts[1] = std::get<0>(pt);
    id2 = std::get<1>(pt);
    thread trdSlave(&PairChannel::recvLoop, this, 1);
    vcTrdHandle.push_back(trdSlave.native_handle());
    trdSlave.detach();
  }
  if (id2 < 0) {
    id2 = id1;
  }

  if (id2 < id1) {
    id = std::to_string(id2 + 1) + "-" + std::to_string(id1 + 1);
  } else {
    id = std::to_string(id1 + 1) + "-" + std::to_string(id2 + 1);
  }

  thread trdWork(&PairChannel::workLoop, this);
  vcTrdHandle.push_back(trdWork.native_handle());
  trdWork.detach();
}

PairChannel::~PairChannel() {
  disposed.store(true);
  for (int i = 0; i < 10; i++) {
    std::this_thread::sleep_for(500ms);
    if (threadRunning.load() <= 0) {
      break;
    }
  }
}

int PairChannel::Start() {
  if (running <= 0) {
    for (int i = 0; i < 2; i++) {
      if (serialPorts[i] != nullptr) {
        serialPorts[i]->SetBaudRate(9600);
        serialPorts[i]->Open();
      }
    }
  }

  running = 1;
  return 0;
}

int PairChannel ::Stop() {
  if (running > 0) {
    running = 0;
    for (int i = 0; i < 2; i++) {
      if (serialPorts[i] != nullptr) {
        serialPorts[i]->Close();
      }
    }
  }
  return 0;
}
string PairChannel::ID() { return id; }

int PairChannel::Match(const string &com1, const string &com2) {
  if (com2 == "") {
    if (port1 == com1) return 0;  // match
    return 2;                     // dismatch
  }
  if ((port1 == com1) && (port2 == com2)) return 0;
  if ((port1 == com2) && (port2 == com1)) return 0;

  if (port1 == com1) return 1;  // has party
  if (port1 == com2) return 1;
  if (port2 == com1) return 1;
  if (port2 == com2) return 1;
  return 2;
}

tuple<string, string, string> PairChannel::PortInfo() {
  return {port1, port2, ""};
}

shared_ptr<Request> PairChannel::getReq(int addr) {
  std::unique_lock<mutex> lk(mtxAllReqs);

  if (addr < 0 || addr >= 256) return nullptr;

  return reqs[addr];
}
int PairChannel::setReq(int addr, shared_ptr<Request> reqNew) {
  std::unique_lock<mutex> lk(mtxAllReqs);

  if (addr < 0 || addr >= 256) return 1;

  reqs[addr] = nullptr;
  reqs[addr] = reqNew;
  return 0;
}
void PairChannel::recvLoop(int index) {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  threadRunning++;
  defer _(nullptr, std::bind([&] { threadRunning--; }));
  for (;;) {
    if (disposed.load()) {
      return;
    }
    if (running <= 0) {
      std::this_thread::sleep_for(10ms);
      continue;
    }
    int length = serialPorts[index]->Read(buffer, 128);
    // if (length > 0) {
    //   std::array<char, 1024> hex1;

    //   std::memcpy(hex1.data(), buffer, length);
    //   SPDLOG_ERROR("{0} {1:n}", index ? port2 : port1,
    //                spdlog::to_hex(std::begin(hex1), std::begin(hex1) +
    //                length));
    // }

    if (workPortIndex != index) continue;
    if (length <= 0) {
      if (disposed.load()) {
        return;
      }
      if (frmLen >= 5) {
        auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

        if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
            (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
          auto req = getReq(frm[0]);
          if (req != nullptr) {
            req->Ack(frm, frmLen);
          }
          auto req0 = getReq(0);
          if (req0 != nullptr) {
            req0->Ack(frm, frmLen);
            setReq(0, nullptr);
          }
        }
      }
      frmLen = 0;
      continue;
    }
    if (disposed.load()) {
      return;
    }
    int find_frame = 0;
    for (int i = 0; i < length; i++) {
      frm[frmLen++] = buffer[i];

      if (frmLen >= sizeof(frm)) {
        frmLen = 0;
      }

      if (frmLen < 5) continue;

      if ((frm[1] <= 4) || (frm[1] == 0x41) ||
          (frm[1] == 0x43)) {  //功能码为  1,2,3,4 或则 为0x41

        if ((frm[2] + 5) == frmLen) {  //数据长度满足
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            frmLen = 0;
          }
        }
      } else if (frm[1] <= 0x10) {  // 0x05 0x06 0x10

        if (frmLen == 8) {
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            frmLen = 0;
          }
        }

      } else if (frm[1] & 0x80) {  //异常功能码

        if (frmLen == 5) {
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            frmLen = 0;
          }
        }
      }

      if (find_frame) {
        find_frame = 0;
        if (spdlog::default_logger()->level() <= spdlog::level::trace) {
          std::array<char, 256> hex;

          std::memcpy(hex.data(), frm, frmLen);

          SPDLOG_TRACE(
              "RX {0} {1:n}", index ? port2 : port1,
              spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
        }
        auto req = getReq(frm[0]);
        if (req != nullptr) {
          req->Ack(frm, frmLen);
        }
        auto req0 = getReq(0);
        if (req0 != nullptr) {
          req0->Ack(frm, frmLen);
          setReq(0, nullptr);
        }
        frmLen = 0;
        //从frm中匹配到完整的数据包后,丢弃余下的数据,不考虑粘包s
        break;
      }
    }
  }
}

void PairChannel::workLoop() {
  threadRunning++;
  defer _(nullptr, std::bind([&] { threadRunning--; }));
  for (;;) {
    if (running == 1) {
      while (reqRealtime != nullptr) {
        if (disposed.load()) {
          return;
        }
        int addr = reqRealtime->frm[0];
        if (portNice[addr] < 0 && (serialPorts[1] != nullptr)) {
          workPortIndex = 1;
        } else {
          workPortIndex = 0;
        }
        if (spdlog::default_logger()->level() <= spdlog::level::trace) {
          std::array<char, 256> hex;

          std::memcpy(hex.data(), reqRealtime->frm, reqRealtime->frmLen);

          SPDLOG_TRACE("{0} {1:n}", workPortIndex ? port2 : port1,
                       spdlog::to_hex(std::begin(hex),
                                      std::begin(hex) + reqRealtime->frmLen));
        }

        int tWait = 200;
        if (reqRealtime->frm[1] == 0x43) {
          if (reqRealtime->frm[3] == 0x02) {  // read custom info
            tWait = 3000;
          } else {
            tWait = 200 + ((reqRealtime->frmLen) << 2);
          }
        }
        if (disposed.load()) {
          return;
        }
        serialPorts[workPortIndex]->Write(reqRealtime->frm,
                                          reqRealtime->frmLen);

        setReq(reqRealtime->Address(), reqRealtime);
        if (disposed.load()) {
          return;
        }
        reqRealtime->Wait(tWait);
        reqRealtime = nullptr;
        cndReq.notify_all();
        std::this_thread::sleep_for(20ms);
      }
    }

    if (running == 1) {
      if (disposed) {
        return;
      }
      unique_lock<mutex> lk(lstMtx);

      if (lstPeriod.empty() == false) {
        auto tran = lstPeriod.front();
        lstPeriod.pop_front();

        if (auto stran = tran.lock()) {
          stran->DO();
          lstPeriod.push_back(tran);
        }
        std::this_thread::sleep_for(15ms);
        continue;
      }
    }
    if (disposed) {
      return;
    }
    std::this_thread::sleep_for(5ms);
  }
}

shared_ptr<Response> PairChannel::Query(int addr, int cmd, int reg, int num) {
  auto req = make_shared<Request>(addr, cmd, reg, num);

  if (portNice[addr] < 0 && (serialPorts[1] != nullptr)) {
    workPortIndex = 1;
  } else {
    workPortIndex = 0;
  }
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "TX {0} {1:n}", workPortIndex ? port2 : port1,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPorts[workPortIndex]->Write(req->frm, req->frmLen);

  setReq(addr, req);

  auto resp = req->Wait(300);

  if (resp == nullptr) {
    portNice[addr] += (workPortIndex == 0 ? -1 : 1);
  } else {
    portNice[addr] += (workPortIndex == 0 ? 1 : -1);
  }

  if (portNice[addr] > 3) {
    portNice[addr] = 3;
  } else if (portNice[addr] < -3) {
    portNice[addr] = -3;
  }

  return resp;
}

shared_ptr<Request> PairChannel::QueryAsync(int addr, int cmd, int reg,
                                            int num) {
  std::unique_lock<mutex> lk(mtxReq);
  cndReq.wait_for(lk, 2000ms, [this]() { return reqRealtime == nullptr; });
  if (reqRealtime == nullptr) {
    auto req = make_shared<Request>(addr, cmd, reg, num);
    reqRealtime = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Request> PairChannel::QueryAsync(int addr, int cmd, char *args,
                                            int len) {
  std::unique_lock<mutex> lk(mtxReq);
  cndReq.wait_for(lk, 2000ms, [this]() { return reqRealtime == nullptr; });
  if (reqRealtime == nullptr) {
    auto req = make_shared<Request>(addr, cmd, const_cast<char *>(args), len);
    reqRealtime = req;
    return req;
  }
  return nullptr;
}

shared_ptr<Response> PairChannel::Set(int addr, int cmd, char *args, int len) {
  auto req = make_shared<Request>(addr, cmd, const_cast<char *>(args), len);

  if (portNice[addr] < 0 && (serialPorts[1] != nullptr)) {
    workPortIndex = 1;
  } else {
    workPortIndex = 0;
  }
  if (spdlog::default_logger()->level() <= spdlog::level::trace) {
    std::array<char, 256> hex;

    std::memcpy(hex.data(), req->frm, req->frmLen);

    SPDLOG_TRACE(
        "{0} {1:n}", workPortIndex ? port2 : port1,
        spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
  }

  serialPorts[workPortIndex]->Write(req->frm, req->frmLen);

  setReq(addr, req);

  auto resp = req->Wait(500);

  if (resp == nullptr) {
    portNice[addr] = !portNice[addr];
  }

  return resp;
}
shared_ptr<Request> PairChannel::SetAsync(int addr, int cmd, int reg, int num,
                                          const char *buffer, int len) {
  std::unique_lock<mutex> lk(mtxReq);
  cndReq.wait_for(lk, 3000ms, [this]() { return reqRealtime == nullptr; });
  if (reqRealtime == nullptr) {
    auto req = make_shared<Request>(addr, cmd, reg, num, buffer, len);
    reqRealtime = req;
    return req;
  }
  return nullptr;
}

void PairChannel::AddPeriod(weak_ptr<Transaction> trans) {
  unique_lock<mutex> lk(lstMtx);
  lstPeriod.push_back(trans);
}
void PairChannel::RemovePeriod(weak_ptr<Transaction> trans) {
  // unique_lock<mutex> lk(lstMtx);
  // lstPeriod.remove(trans);
}
void PairChannel::ReOpenPort() {
  for (int i = 0; i < 2; i++) {
    if (serialPorts[i] != nullptr) {
      serialPorts[i]->Close();
      std::this_thread::sleep_for(50ms);
      serialPorts[i]->SetBaudRate(9600);
      serialPorts[i]->Open();
    }
  }
}

}  // namespace transfer
}  // namespace biz
}  // namespace xassets