

#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Util/CRC16.h>

#include <thread>

using namespace std;
namespace xassets {
namespace biz {
namespace transfer {

PairChannel::PairChannel(const string &master, const string &slave) {
  disposed = false;
  running = -1;
  workRealtime = nullptr;
  if (master != "") {
    serialPorts[0] = make_shared<SerialPort>(master);
    thread trdMaster(&PairChannel::recvLoop, this, 0);
    trdMaster.detach();
  }
  if (slave != "") {
    serialPorts[1] = make_shared<SerialPort>(slave);
    thread trdSlave(&PairChannel::recvLoop, this, 1);
    trdSlave.detach();
  }

  thread trdWork(&PairChannel::workLoop, this);
  trdWork.detach();
}

PairChannel::~PairChannel() { disposed = true; }

int PairChannel::Start() {
  running = 1;
  return 0;
}

int PairChannel ::Stop() {
  running = 0;
  return 0;
}

void PairChannel::recvLoop(int index) {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  for (;;) {
    if (disposed) {
      if (serialPorts[index] != nullptr) {
        serialPorts[index] = nullptr;
      }
      break;
    }

    if (running == 1) {
      serialPorts[index]->SetBaudRate(9600);
      serialPorts[index]->Open();
      running = 2;
    } else if (running == 0) {
      serialPorts[index]->Close();
      running = -1;
    }
    if (running == -1) {
      std::this_thread::sleep_for(100ms);
      continue;
    }

    if (running == 2) {  // serial already open

      int length = serialPorts[index]->Read(buffer, 128);

      if (length <= 0) {
        if (frmLen > 0) {
          auto crc =
              util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

          if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
              (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
            auto req = reqs[frm[0]];
            if (req != nullptr) {
              req->Ack(frm, frmLen);
            }
            frmLen = 0;
          }
        }

        continue;
      }
      for (int i = 0; i < length; i++) {
        frm[frmLen++] = buffer[i];

        if (frmLen >= sizeof(frm)) {
          frmLen = 0;
        }

        if (frmLen >= 5) {
          auto crc =
              util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

          if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
              (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
            auto req = reqs[frm[0]];
            if (req != nullptr) {
              req->Ack(frm, frmLen);
            }
            frmLen = 0;
          }
        }
      }
    }
  }
}

void PairChannel::workLoop() {
  for (;;) {
    if (disposed) {
      break;
    }

    if (running == 2) {
      // auto resp = Query(1, 2, 0, 20);
      // if (resp != nullptr) {
      //   std::cout << "OK" << std::time(nullptr) << std::endl;
      // }

      unique_lock<mutex> lk(rMtx);

      if (workRealtime != nullptr) {
        workRealtime->DO();
        workRealtime = nullptr;
      }
    }

    if (running == 2) {
      unique_lock<mutex> lk(lstMtx);

      if (lstPeriod.empty() == false) {
        auto tran = lstPeriod.front();
        lstPeriod.pop_front();

        tran->DO();
        lstPeriod.push_back(tran);
        continue;
      }
    }
  }
}

shared_ptr<Response> PairChannel::Query(int addr, int cmd, int reg, int num) {
  auto req = make_shared<Request>(addr, cmd, reg, num);

  serialPorts[0]->Write(req->frm, req->frmLen);

  reqs[addr] = req;

  return req->Wait(200);
}

void PairChannel::AddPeriod(shared_ptr<Transaction> trans) {
  unique_lock<mutex> lk(lstMtx);
  lstPeriod.push_back(trans);
}
void PairChannel::RemovePeriod(shared_ptr<Transaction> trans) {
  unique_lock<mutex> lk(lstMtx);
  lstPeriod.remove(trans);
}

}  // namespace transfer
}  // namespace biz
}  // namespace xassets