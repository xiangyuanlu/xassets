
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Config/ConfigStrip.h>

using namespace xassets::biz::transfer;
using namespace xassets::config;
namespace xassets {

namespace biz {

AssetsManager::AssetsManager() {
  // Channel manage
  ConfigPort& cfgPt = ConfigPort::GetInstance();

  auto num = cfgPt.PortNum();
  for (auto i = 0; i < num; i++) {
    string pair = cfgPt.PortPair(i);
    if (pair == "") continue;

    if (mapChannel.count(pair)) continue;
    int pos = pair.find("-");
    if (pos <= 0) continue;

    int master = std::stoi(pair.substr(0, pos));
    int slave = std::stoi(pair.substr(pos + 1));
    string portName = cfgPt.PortName(i);
    if (master == slave) {
      shared_ptr<Channel> channel = make_shared<PairChannel>(portName, "");
      mapChannel[pair] = channel;
    } else {
      string portName1 = cfgPt.PortName(slave - 1);
      shared_ptr<Channel> channel =
          make_shared<PairChannel>(portName, portName1);
      mapChannel[pair] = channel;
    }
  }

  // Strip Manage
  ConfigStrip& cfgStrip = ConfigStrip::GetInstance();

  auto numStrip = cfgStrip.StripNum();

  for (int i = 0; i < numStrip; i++) {
    int id = cfgStrip.StripID(i);
    if (id <= 0) continue;  // invalid
    string esn = cfgStrip.StripESN(i);
    if (esn == "") continue;

    if (mapStrip.count(esn)) continue;

    int addr = cfgStrip.StripAddress(i);
    string name = cfgStrip.StripName(i);
    string ver = cfgStrip.StripVersion(i);
    string insMod = cfgStrip.StripInsMod(i);
    string pair = cfgStrip.StringPair(i);

    shared_ptr<Channel> chan = nullptr;
    if (mapChannel.count(pair)) {
      chan = mapChannel[pair];
    }
    auto strip =
        make_shared<AssetStrip>(id, addr, 3, esn, name, ver, insMod, chan);
    mapStrip[esn] = strip;
  }

  // start channel

  for (auto chan : mapChannel) {
    chan.second->Start();
  }
}

AssetsManager::~AssetsManager() {}
AssetsManager& AssetsManager::GetInstance() {
  static AssetsManager mng;
  return mng;
}

vector<shared_ptr<AssetStrip>> AssetsManager::GetStrips() {
  vector<shared_ptr<AssetStrip>> vectStrip;

  return vectStrip;
}

int AssetsManager::AddStrip(int master, int slave, int addr) { return 0; }
}  // namespace biz
}  // namespace xassets