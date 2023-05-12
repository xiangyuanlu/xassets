
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Config/ConfigStrip.h>
#include <spdlog/spdlog.h>

#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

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
    string portName = cfgPt.PortAlias(i);
    if (master == slave) {
      shared_ptr<Channel> channel;
      if (portName == "COM9" || portName == "COM10") {
        auto& zigMng = ZigbeeManager::GetInstance();
        channel = zigMng.GetZigbeeChannel(portName);
      } else {
        channel = make_shared<PairChannel>(portName, "");
      }

      mapChannel[pair] = channel;
    } else {
      string portName1 = cfgPt.PortAlias(slave - 1);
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

    string pair = cfgStrip.StringPair(i);
    if (mapChannel.count(pair) <= 0) continue;
    int addr = cfgStrip.StripAddress(i);
    string name = cfgStrip.StripName(i);
    string ver = cfgStrip.StripVersion(i);
    string insMod = cfgStrip.StripInsMod(i);
    int tryCnt = cfgStrip.StripTrycnt(i);
    shared_ptr<Channel> chan = mapChannel[pair];

    auto strip =
        make_shared<AssetStrip>(id, addr, tryCnt, esn, name, ver, insMod, chan);
    // EnableCollect(chan, strip, true);
    strip->Collection(true);
    mapStripID[chan->ID() + ":" + std::to_string(addr)] = strip;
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

shared_ptr<AssetStrip> AssetsManager::GetStrip(const string& idTxt, bool esn) {
  unique_lock<mutex> lk(mtxStrip);

  shared_ptr<AssetStrip> strip = nullptr;
  for (auto itm : mapStripID) {
    if (esn) {
      if (itm.second->ESN() == idTxt) {
        strip = itm.second;
        break;
      }
    } else {
      if (itm.second->RID() == idTxt) {
        strip = itm.second;
        break;
      }
    }
  }
  return strip;
}

json AssetsManager::ToGjJson() {
  std::unique_lock<mutex> lk(mtxStrip);

  json js;
  json jsData;
  bool errorFlag = true;
  for (auto itm : mapStripID) {
    json tempJ = itm.second->ToGjJson();
    if (!tempJ.empty()) {
      jsData.push_back(tempJ);
      errorFlag = false;
    }
  }

  if (errorFlag) {
    js["err_code"] = -100;
    js["data"] = nullptr;
    return js;
  }

  js["data"] = jsData;
  js["err_code"] = 0;
  return js;
}
json AssetsManager::ToTxJson() {
  std::unique_lock<mutex> lk(mtxStrip);

  json js;
  json jsData;
  bool errorFlag = true;
  for (auto itm : mapStripID) {
    json tempJ = itm.second->ToTXJson();
    if (!tempJ.empty()) {
      jsData.push_back(tempJ);
      errorFlag = false;
    }
  }

  if (errorFlag) {
    js["err_code"] = -100;
    js["data"] = nullptr;
    return js;
  }

  js["data"] = jsData;
  js["err_code"] = 0;
  return js;
}
vector<shared_ptr<AssetStrip>> AssetsManager::GetStrips() {
  vector<shared_ptr<AssetStrip>> vectStrip;
  std::unique_lock<mutex> lk(mtxStrip);

  for (auto itm : mapStripID) {
    vectStrip.push_back(itm.second);
  }
  return vectStrip;
}
vector<shared_ptr<AssetStrip>> AssetsManager::GetStrips(int sts,
                                                        const string& rid) {
  vector<shared_ptr<AssetStrip>> vectStrip;
  std::unique_lock<mutex> lk(mtxStrip);

  for (auto itm : mapStripID) {
    auto strip = itm.second;

    if (strip->Match(sts - 1, rid)) {
      vectStrip.push_back(strip);
    }
  }
  return vectStrip;
}

vector<shared_ptr<AssetStrip>> AssetsManager::GetStrips(const string& pPort,
                                                        const string& sPort,
                                                        const string& cSts,
                                                        const string& addr) {
  vector<shared_ptr<AssetStrip>> vectStrip;
  std::unique_lock<mutex> lk(mtxStrip);

  for (auto itm : mapStripID) {
    auto strip = itm.second;

    if (strip->Match(pPort, sPort, cSts, addr)) {
      vectStrip.push_back(strip);
    }
  }
  return vectStrip;
}

int AssetsManager::AddStrip(const string& com1, const string& com2, int addr,
                            string name, string version, int install_mode) {
  shared_ptr<Channel> channel = nullptr;
  {
    std::unique_lock<mutex> lk(mtxChannel);
    for (auto itm : mapChannel) {
      auto match = itm.second->Match(com1, com2);
      if (match == 1) return -1;  // conflit with pairchannel
      if (match == 0) {
        channel = itm.second;
        break;
      }
    }
    if (channel == nullptr) {
      if (com1 == "COM9" || com1 == "COM10") {
        auto& zigMng = ZigbeeManager::GetInstance();
        channel = zigMng.GetZigbeeChannel(com1);
      } else {
        channel = make_shared<PairChannel>(com1, com2);
      }
      channel->Start();
      std::this_thread::sleep_for(200ms);
    }
#ifdef RAINBOW_C
    auto p_channel = std::dynamic_pointer_cast<PairChannel>(channel);
    p_channel->ReOpenPort();
#endif
    string stripID = channel->ID() + ":" + std::to_string(addr);
    SPDLOG_DEBUG("add new strip {0}", stripID);
    std::unique_lock<mutex> slk(mtxStrip);
    if (mapStripID.count(stripID) > 0) {
      return -1;
    }

    auto req = channel->QueryAsync(addr, 3, 4, 1);  // query version
    if (req == nullptr) {
      return -2;
    }
    auto res = req->Wait(1000);
    if (res == nullptr) return -3;

    if (mapChannel.count(channel->ID()) == 0) {
      mapChannel[channel->ID()] = channel;  // add channel
    }

    string insMode = "U";
    if (install_mode == 2) insMode = "L";
    // add strip
    auto strip = make_shared<AssetStrip>(0, addr, 3, "", name, version, insMode,
                                         channel);
    mapStripID[stripID] = strip;

    strip->Collection(true);

    SPDLOG_DEBUG("detect new strip {0}", stripID);
    ConfigPort::GetInstance().UpdatePair(channel->ID());
  }

  return 0;
}

int AssetsManager::EnableCollect(const vector<string>& strips, bool enable) {
  std::unique_lock<mutex> lk(mtxStrip);

  for (auto s : strips) {
    for (auto itm : mapStripID) {
      if (itm.second->ESN() == s) {
        itm.second->Collection(enable);
        break;
      }
    }
  }

  return 0;
}

int AssetsManager::DeleteStrips(const vector<string>& strips) {
  std::unique_lock<mutex> lk(mtxStrip);

  std::vector<string> stripsID;

  for (auto s : strips) {
    for (auto itm : mapStripID) {
      if (itm.second->ESN() == s) {
        itm.second->Dispose();
        stripsID.push_back(itm.first);

        break;
      }
    }
  }

  ConfigStrip::GetInstance().Save();
  for (auto id : stripsID) {
    mapStripID.erase(id);
  }

  std::vector<string> channelsID;
  for (auto itm : mapStripID) {
    auto id = itm.second->ChannelID();
    if (id.empty() == false) {
      channelsID.push_back(id);
    }
  }
  std::vector<string> chanDelID;

  for (auto itm : mapChannel) {
    auto id = itm.second->ID();
    bool del = true;
    for (auto idR : channelsID) {
      if (id == idR) {
        del = false;
        break;
      }
    }
    if (del) {
      chanDelID.push_back(itm.first);
      ConfigPort::GetInstance().DeletePair(itm.first);
    }
  }

  ConfigPort::GetInstance().Save();
  for (auto id : chanDelID) {
    mapChannel.erase(id);
  }

  return 0;
}

int AssetsManager::DeleteAllStrips() {
  std::unique_lock<mutex> lk(mtxStrip);

  for (auto itm : mapStripID) {
    itm.second->Dispose();
  }
  mapStripID.clear();
  ConfigStrip::GetInstance().Save();

  for (auto itm : mapChannel) {
    ConfigPort::GetInstance().DeletePair(itm.first);
  }
  mapChannel.clear();
  ConfigPort::GetInstance().Save();
  return 0;
}

int AssetsManager::UpdateAssetID(const string& esn) {
  shared_ptr<AssetStrip> strip = nullptr;
  {
    std::unique_lock<mutex> lk(mtxStrip);

    for (auto itm : mapStripID) {
      if (itm.second->ESN() == esn) {
        strip = itm.second;
        break;
      }
    }
  }
  if (strip == nullptr) return -1;

  return strip->UpdateAsset(strip->RID());
}

int AssetsManager::UpdateAssetID(const string& esn, const string& rid,
                                 int indMOd, int retry, const string nPrefix) {
  shared_ptr<AssetStrip> strip = nullptr;
  {
    std::unique_lock<mutex> lk(mtxStrip);

    for (auto itm : mapStripID) {
      if (itm.second->ESN() == esn) {
        strip = itm.second;
        break;
      }
    }
  }
  if (strip == nullptr) return -1;

  return strip->UpdateAsset(rid, indMOd, retry, nPrefix);
}

bool AssetsManager::CheckPairChannel(const string& com1, const string& com2) {
  shared_ptr<Channel> channel = nullptr;
  {
    std::unique_lock<mutex> lk(mtxChannel);
    for (auto itm : mapChannel) {
      auto match = itm.second->Match(com1, com2);
      if (match == 1) return false;  // conflit with pairchannel
      if (match == 0) {
        channel = itm.second;
        break;
      }
    }
  }
  return true;
}

shared_ptr<Channel> AssetsManager::GetPairChannel(const string& com1,
                                                  const string& com2) {
  shared_ptr<Channel> channel = nullptr;
  {
    std::unique_lock<mutex> lk(mtxChannel);
    for (auto itm : mapChannel) {
      auto match = itm.second->Match(com1, com2);
      if (match == 1) return nullptr;  // conflit with pairchannel
      if (match == 0) {
        channel = itm.second;
        break;
      }
    }
    if (channel == nullptr) {
      if (com1 == "COM9" || com1 == "COM10") {
        auto& zigMng = ZigbeeManager::GetInstance();
        channel = zigMng.GetZigbeeChannel(com1);
      } else {
        channel = make_shared<PairChannel>(com1, com2);
      }

      channel->Start();
      std::this_thread::sleep_for(200ms);
    }

    if (mapChannel.count(channel->ID()) == 0) {
      mapChannel[channel->ID()] = channel;  // add channel
    }
  }
  return channel;
}

bool AssetsManager::DelPairChannel(const string& com1, const string& com2) {
  //查询PairChannel下是否还有资产条，如果有则删除失败
  auto strips = GetStrips(com1, com2, "", "");
  if (strips.size() > 0) {
    return false;
  }
  std::unique_lock<mutex> lk(mtxChannel);
  for (auto itm : mapChannel) {
    auto match = itm.second->Match(com1, com2);
    if (match == 0) {
      string id = itm.second->ID();
      mapChannel.erase(id);
      break;
    }
  }
  return true;
}

int AssetsManager::Invalidate(int mod) {
  std::unique_lock<mutex> lk(mtxStrip);
  for (auto itm : mapStripID) {
    auto strip = itm.second;
    strip->Invalidate(mod);
  }
  return 0;
}
}  // namespace biz
}  // namespace xassets