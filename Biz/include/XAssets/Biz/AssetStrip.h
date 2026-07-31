#pragma once

#include <XAssets/Biz/ETag.h>
#include <XAssets/Biz/Transfer/Channel.h>
#include <XAssets/Biz/Transfer/Transaction.h>

#include <cinatra/nlohmann_json.hpp>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <vector>
#include <atomic>

#include "XAssets/Biz/Monitor/Telemetry.h"

using namespace std;
using namespace xassets::biz::transfer;
using json = nlohmann::json;
using jsonF = nlohmann::basic_json<std::map, std::vector, std::string, bool,
                                   std::int64_t, std::uint64_t, float>;
namespace xassets {
namespace biz {

enum StripState {
  IDLE,
  QueryESN,
  QueryRID,
  QueryInfo,
  QuerySelfCheck,
  QueryUStatus,
  QueryULed,
  QueryCabInfo,
  QueryLedTac,
  CheckUChange,
  // UpgradePending,
  // Upgrade,
  // UpgradeFinished,
};

class AssetStrip : public Transaction {
 public:
  AssetStrip(int index, int addr, int trycnt, string esn, string name,
             string version,
             string insMod,  // instal mode
             shared_ptr<transfer::Channel> channel);
  void Dispose();
  void PreDispose();

 public:
  json ToJson();
  json ToTXJson();
  json ToGjJson();
  json JsonDetial();
  jsonF JsonThTX(int i, int& err);  //腾讯格式的温湿度json
  jsonF JsonThGJ(int i, int& err);  //共济格式的温湿度json
  vector<string> GetAbnormalTypes();
  vector<shared_ptr<AbnormalDev>> GetAbnormalDevs();
  vector<shared_ptr<ETag>> GetTags();
  string ESN();
  string RID();
  string ChannelID();
  int Collection(bool enable);
  bool Match(int sts, const string& trid);
  bool Match(const string& pPort, const string& sPort, const string& cSts,
             const string& addr);

  int UpdateAsset(const string& trid);
  int UpdateAsset(int insMOd, bool isAsync = true);
  int UpdateAsset(const string& trid, int insMOd, int retry,
                  const string nPrefix);

  int ReadLedTac();
  int SetLedTac(const string& info);
  int SetCabInfo(int addr, const string& id, int uLen, int status);
  int SetCabInfo(int addr, const char* uInfos, int uCnt);

  int SetTagInfo(int u_pos, const string& info);
  int ReadTagInfo(int u_pos, string& info);
  int SetTagULen(int u_pos, int len);
  bool CheckUpgrade();
  int Upgrade(int state);

  int Invalidate(int mod);
  int MasterPort();

  int SetLed(int index, int state);
  int ResetLed();
  bool LedDone();
  int LedResult();
  json LedJson();

  bool GetStatusComm();

  string ReadTagUSn(int u_pos);
  int SetTagUSn(int u_pos, const string& sn);

 protected:
  int DO() override;
  int DO(std::shared_ptr<Response> resp) override;

 private:
  const int BulkNum = 16;
  const int BulkNumZigbee = 8;
  int index;
  int addr;
  int tryCnt;
  int stripType = 0;
  int MaxTimeout = 3;
  int masterPort = 0;
  string esn;  // strip id
  string rid;  // assets id
  string cid;  // id in cmdb
  string name;
  string version;
  string versionWant;
  int versionSwitch = 0;
  string insMod;  // instal mode
  string insModExpt;
  string self_status;
  string led_tac;  // led tactic
  shared_ptr<transfer::Channel> channel;
  mutex tagWriteMtx;

  int collection = -1;  // 0 collect 1,stop
  int realCollec = -1;  // real collection state
  int upgradeSts = -1;  // 1:start upgrade,

  map<string, shared_ptr<Telemetry>> mpTelemetry;

  bool ledSetFlag;
  atomic<int> pair_channel_idx = 0;
  void SwitchPairChannel();
  int BuildReqChanAddr();

 private:
  int stripChannelType = 1;  // 1=wire 2=wireless
  atomic<StripState> state = QueryESN;
  atomic<StripState> stateNext = QueryESN;
  int resetNum = 0;
  int UNum = -1;  // U number
  int timeout = 0;
  shared_ptr<ETag> etags[64] = {nullptr};

  bool stripReadDataFinish_;  // strip read all data finish
  int8_t ledSet[64] = {0};    // >0 ledstate ,<0 result[], 0 ok

  time_t timeUpdate = 0;
  time_t timeInvalid = 0;
  int ValuePushMax = 5 * 60;
  int TempeDiffMax = 50;
  int HumiDiffMax = 300;
  int qcUSts = 0;  // u status query count
  int envVal[12] = {
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
  };

  int prevValue[22] = {
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
      0xffff,
  };
  int prevTime[22] = {0};

  std::string prevTxtValue[20] = {
      "", "", "", "", "", "", "", "", "", "",
      "", "", "", "", "", "", "", "", "", "",
  };
  time_t timeEnvUpdate = 0;
  time_t timeAbnormalLatest = 0;
  int uQueryed = 0;

 private:
  string EnvTxt(int val);
  int WaitTagWriteDone(const string& operation, int u_pos);
  int VerifyTagULen(int u_pos, int expectedLen);

  void AddTelemetry(string parentId, function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter,
                    function<int(string)> setter);

  void QuerySelfStatus();

  shared_ptr<Metric> GetEnvMetric(int index);

  int DoUpgrade();
};
}  // namespace biz
}  // namespace xassets
