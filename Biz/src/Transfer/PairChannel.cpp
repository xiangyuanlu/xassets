

#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Util/CRC16.h>

#include <thread>

using namespace std;
namespace xassets {
namespace biz {
namespace transfer {

PairChannel::PairChannel(const string &master, const string &slave) {
  disposed = false;
  running = -1;

  if (master != "") {
    serialPorts[0] = make_shared<SerialPort>(master);
    thread trdMaster(&PairChannel::workLoop, this, 0);
    trdMaster.detach();
  }
  if (slave != "") {
    serialPorts[1] = make_shared<SerialPort>(slave);
    thread trdSlave(&PairChannel::workLoop, this, 1);
    trdSlave.detach();
  }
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

void PairChannel::workLoop(int index) {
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
          frmLen = 0;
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

          if ((frm[frmLen - 1] == (char)(crc & 0xff)) &&
              (frm[frmLen - 2] == (char)((crc >> 8) & 0xff))) {
          }
        }
      }
    }
  }
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets