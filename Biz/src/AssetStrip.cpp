
#include <XAssets/Biz/AssetStrip.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Config/ConfigStrip.h>
using namespace xassets::config;
namespace xassets {
namespace biz {

AssetStrip::AssetStrip(int index, int addr, int tryCnt, string esn, string name,
                       string version,
                       string insMod,  // instal mode
                       shared_ptr<transfer::Channel> channel)
    : index(index),
      addr(addr),
      tryCnt(tryCnt),
      esn(esn),
      name(name),
      version(version),
      insMod(insMod),
      channel(channel) {
  if (index <= 0) {  // add to config
    ConfigStrip::GetInstance().AddStrip(addr, name, version, channel->ID());
  }
  if (channel != nullptr) {
    if (auto pc = dynamic_pointer_cast<PairChannel>(channel)) {
      pc->AddPeriod(shared_ptr<Transaction>(this));
    }
  }
}

int AssetStrip::DO() {
  auto pc = dynamic_pointer_cast<PairChannel>(channel);
  auto rc = 0;
  switch (state) {
    case QueryESN: {  // query esn
      auto resp = pc->Query(addr, ModbusReadBytes, 0x200, 10);
      if (resp != nullptr) {
        esn = resp->GetString();
        std::cout << esn << std::endl;
        state = QueryVersion;
      }
    } break;
    case QueryVersion: {  // query version
      auto resp = pc->Query(addr, ModbusReadBytes, 0x04, 1);
      if (resp != nullptr) {
        auto verNum = resp->GetUint16(0);
        switch (verNum >> 8) {
          case 0x3c:
            version = "4.6." + to_string(verNum & 0xff);
            break;
          case 48:
            version = "4.8." + to_string(verNum & 0xff);
            break;
          case 46:
            version = "4.6." + to_string(verNum & 0xff);
            break;
        }
        state = QueryUNum;
        ConfigStrip::GetInstance().UpdateStrip(index, esn, "U", version);
      }
    } break;
    case QueryUNum: {  // U num
      auto resp = pc->Query(addr, ModbusReadBytes, 0x03, 1);
      if (resp != nullptr) {
        UNum = resp->GetUint16(0);
        state = QueryUStatus;
      }
    } break;
    case QueryUStatus: {
      auto resp = pc->Query(addr, 0x04, 0x00, 32);
      if (resp != nullptr) {
        // for (int i = 0; i < UNum; i++) {
        //   if (resp->GetBit(i) == 1) {
        //   }
        // }
        // std::cout << resp->Dump() << std::endl;
        // state = CheckUChange;
      }

    } break;
    case CheckUChange: {
    } break;
    default:
      break;
  }

  return rc;

  return 0;
  // query U num
  if (UNum <= 0) {
    auto resp = pc->Query(addr, 0x03, 0x03, 1);
    if (resp != nullptr) {
      UNum = resp->GetUint16(0);
      std::cout << UNum << std::endl;
    }
    return 0;
  }

  return 0;
}
}  // namespace biz
}  // namespace xassets