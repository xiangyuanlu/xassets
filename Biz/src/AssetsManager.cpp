
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Config/ConfigStrip.h>
#include <XAssets/Util/Time.h>
#include <spdlog/spdlog.h>

#include <thread>
#include <fstream>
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
        if (0 == access("/dev/i2c-5", F_OK)) {
        channel = make_shared<PairChannel>(portName, "");
        }else{
        auto& zigMng = ZigbeeManager::GetInstance();
        channel = zigMng.GetZigbeeChannel(portName);
        }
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
    for (auto &id : testCreatChannel) {
      if(mapChannel.count(id)&& nullptr !=mapChannel[id]){
        mapChannel[id]->Stop();
      }
    }
    if(testCreatChannel.size() > 0){
      std::this_thread::sleep_for(1200ms);
    }
    for (auto &id : testCreatChannel) {
      if(mapChannel.count(id)){
        SPDLOG_INFO("delete channel created by order test id:{0}", id);
        mapChannel.erase(id);
      }
    }
    if(testCreatChannel.size() > 0){
      std::this_thread::sleep_for(300ms);
    }
    testCreatChannel.clear();

    for (auto itm : mapChannel) {
      auto match = itm.second->Match(com1, com2);
      if (match == 1) return -1;  // conflit with pairchannel
      if (match == 0) {
        channel = itm.second;
        break;
      }
    }
    if (channel == nullptr) {
        SPDLOG_INFO("pairchannel com1:{0}  com2:{1}  do not get channel from map :{0}", com1, com2);
      if (com1 == "COM9" || com1 == "COM10") {
          if (0 == access("/dev/i2c-5", F_OK)) {
            channel = make_shared<PairChannel>(com1, com2);
          }else{
            auto& zigMng = ZigbeeManager::GetInstance();
            channel = zigMng.GetZigbeeChannel(com1);
          }
      } else {
        channel = make_shared<PairChannel>(com1, com2);
      }
      channel->Start();
      std::this_thread::sleep_for(1000ms);
    }
#ifdef RAINBOW_C
    auto p_channel = std::dynamic_pointer_cast<PairChannel>(channel);
    p_channel->ReOpenPort();
#endif
    if (mapChannel.count(channel->ID()) == 0) {
      mapChannel[channel->ID()] = channel;  // add channel
    }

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
    auto res = req->Wait(1500);
    if (res == nullptr) return -3;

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
        itm.second->PreDispose();
        break;
      }
    }
  }

  std::this_thread::sleep_for(2000ms);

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
    if(mapChannel.count(id) && nullptr != mapChannel[id]){
      mapChannel[id]->Stop();
    }
  }

  for (auto id : chanDelID) {
    if(mapChannel.count(id)){
    mapChannel.erase(id);
  }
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
                                                  const string& com2, uint8_t mod) {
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
        if (0 == access("/dev/i2c-5", F_OK)) {
          channel = make_shared<PairChannel>(com1, com2);
        }else{
        auto& zigMng = ZigbeeManager::GetInstance();
        channel = zigMng.GetZigbeeChannel(com1);
        }
      } else {
        channel = make_shared<PairChannel>(com1, com2);
      }
      channel->Start();
      if(1 ==mod){
        SPDLOG_INFO("add channel created by order test id:{0}", channel->ID());
        testCreatChannel.push_back(channel->ID());
        std::this_thread::sleep_for(1000ms);
      }
      std::this_thread::sleep_for(500ms);
    }

    if (mapChannel.count(channel->ID()) == 0) {
      mapChannel[channel->ID()] = channel;  // add channel
    }
  }
  return channel;
}

bool AssetsManager::DelPairChannel(const string& com1, const string& com2) {

  for (auto &id : testCreatChannel){
    if(mapChannel.count(id) && nullptr != mapChannel[id]){
      mapChannel[id]->Stop();
    }
  }
  std::this_thread::sleep_for(1000ms);

  for (auto &id : testCreatChannel) {
    if (mapChannel.count(id)){
      SPDLOG_INFO("delete channel created by order test id:{0}", id);
      mapChannel.erase(id);
    }
  }

  testCreatChannel.clear();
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

  //get all abnormals
vector<shared_ptr<AbnormalDev>> AssetsManager::GetAbnornalDevs(){
  auto strips = GetStrips();
  vector<shared_ptr<AbnormalDev>> vec;
  for(auto& s : strips){
    auto s_d = s->GetAbnormalDevs();
    vec.insert(vec.end(),s_d.begin(),s_d.end());
  }
  return vec;
}

vector<shared_ptr<AbnormalDev>> AssetsManager::SelectAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type,AbnormalType ab_type,
      long t_b, long t_e){
  vector<shared_ptr<AbnormalDev>> vec;
  SPDLOG_TRACE("--abnormal dev esn_p:{0} name_p:{1} dev_type:{2} ab_type:{3} t_b:{4} t_e:{5}", esn_p,name_p,dev_type,ab_type,t_b,t_e);
  auto devs = GetAbnornalDevs();
  for (auto &dev : devs) {
    if(! esn_p.empty() && (string::npos == dev->esn.find(esn_p)) ){continue;}
    if(! name_p.empty() && (string::npos == dev->name.find(name_p))){continue;}
    if(dev_type != AbnormalDevType::AllDev && dev_type != dev->dev){continue;}
    if(ab_type != AbnormalType::AllType && ab_type != dev->ab_type){continue;}
    if(t_b > 0 && t_b > dev->tm){continue;}
    if(t_e > 0 && t_e < dev->tm){continue;}
    vec.push_back(dev);
  }
  return vec;
}
  //filte accord params niming
json AssetsManager::GetAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type,AbnormalType ab_type,long t_b, long t_e){
  SPDLOG_TRACE("--abnormal get devs show");
  auto dev2Json = [](std::shared_ptr<AbnormalDev> dev) {
    json j;
    j["esn"] = dev->esn;
    j["name"] = dev->name;
    j["device"] = dev->dev == AbnormalDevType::Strip? "资产条" : "U位";
    j["uindex"] = dev->dev == AbnormalDevType::Strip? "-" : std::to_string( dev->uindex);
    j["type"] = TAG_ABNORMAL_MSG[dev->ab_type];
    j["error_code"] = dev->err_code;
    j["time"] = dev->tm;  // std::time(nullptr);
    return j;
  };
  json js;

  auto ab_devs = SelectAbnornalDevs(esn_p, name_p, dev_type, ab_type, t_b, t_e);
  for (auto &dev : ab_devs) {
    auto j = dev2Json(dev);
    js.push_back(j);
  }
  return js;
}

void AssetsManager::GetAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type, AbnormalType ab_type, long t_b, long t_e, string &file_path){
  SPDLOG_TRACE("--abnormal get devs download csv file");
  auto ab_devs = SelectAbnornalDevs(esn_p, name_p, dev_type, ab_type, t_b, t_e);
  string content =
      "资产条ESN号,资产条名称,设备类型,所在U位,异常类型,错误代码,创建时间\n";

  for(auto & dev:ab_devs){
    string dev_str = dev->dev == AbnormalDevType::Strip? "资产条": "U位";
    string u_str = dev->uindex == 0? "-" : std::to_string(dev->uindex);
    content +="'" + dev->esn + "," + + "'" + dev->name+ "," + dev_str+ "," + u_str+ "," + TAG_ABNORMAL_MSG[dev->ab_type] + "," + dev->err_code+ "," + CTime::TimestampToString(dev->tm, 0) +"\n";
    if (content.size() > 65536) {  // 64k
      fstream out(file_path, ios::out | ios::binary | ios::app);
      if (out.is_open()) {
        out.write(content.c_str(), content.size());
        out.close();
        content.clear();
        content.shrink_to_fit();
      }
    }
  }

  if (content.size() > 0) {
    fstream out(file_path, ios::out | ios::binary | ios::app);
    if (out.is_open()) {
      out.write(content.c_str(), content.size());
      out.close();
      content = "";
    }
  }
}

}  // namespace biz
}  // namespace xassets