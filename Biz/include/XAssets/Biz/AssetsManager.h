#pragma once

#include <XAssets/Biz/Transfer/Channel.h>

#include <cinatra/nlohmann_json.hpp>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "AssetStrip.h"

using namespace xassets::biz::transfer;
using namespace std;
using json = nlohmann::json;
namespace xassets {
namespace biz {

class AssetsManager {
  friend class AssetStrip;

 public:
  static AssetsManager& GetInstance();

 public:
  shared_ptr<AssetStrip> GetStrip(const string& ID, bool esn = true);
  vector<shared_ptr<AssetStrip>> GetStrips();
  vector<shared_ptr<AssetStrip>> GetStrips(int sts, const string& rid);
  vector<shared_ptr<AssetStrip>> GetStrips(const string& pPort,
                                           const string& sPort,
                                           const string& cSts,
                                           const string& addr);

  int AddStrip(const string& com1, const string& com2, int addr, string name,
               string version, int install_mode = 1);

  int EnableCollect(const vector<string>& strips, bool enable);

  int DeleteStrips(const vector<string>& strips);
  int DeleteAllStrips();

  int UpdateAssetID(const string& esn);
  int UpdateAssetID(const string& esn, const string& rid, int indMOd, int retry,
                    const string nPrefix);
  bool CheckPairChannel(const string& com1, const string& com2);

  shared_ptr<Channel> GetPairChannel(const string& com1, const string& com2, uint8_t mod = 0);  //mod = 0, mod = 1 creat from test
  bool DelPairChannel(const string& com1, const string& com2);

  int Invalidate(int mod);

  json ToTxJson();
  json ToGjJson();
  //get all abnormals
  vector<shared_ptr<AbnormalDev>> GetAbnornalDevs();
  //filte accord
  vector<shared_ptr<AbnormalDev>> SelectAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type,
        AbnormalType abnormal_type, long t_b, long t_e);
  json GetAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type,AbnormalType abnormal_type,
       long t_b, long t_e);
  void GetAbnornalDevs(const string &esn_p,const string &name_p, AbnormalDevType dev_type,AbnormalType abnormal_type,
       long t_b, long t_e, string &fileName);

 private:
  mutex mtxChannel;
  std::map<string, shared_ptr<Channel>> mapChannel;
  std::vector<string> testCreatChannel;

  mutex mtxStrip;

  std::map<string, shared_ptr<AssetStrip>> mapStripID;

 private:
  AssetsManager();
  ~AssetsManager();
  AssetsManager(const AssetsManager&) = delete;
  AssetsManager& operator=(const AssetsManager&) = delete;
};
}  // namespace biz
}  // namespace xassets