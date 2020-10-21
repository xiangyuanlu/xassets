#pragma once

#include <XAssets/Biz/ETag.h>
#include <XAssets/Biz/Transfer/Channel.h>
#include <XAssets/Biz/Transfer/Transaction.h>

#include <cinatra/nlohmann_json.hpp>
#include <functional>
#include <iostream>
#include <memory>
#include <vector>

using namespace std;
using namespace xassets::biz::transfer;
using json = nlohmann::json;
namespace xassets {
namespace biz {

enum StripState {
  IDLE,
  QueryESN,
  QueryInfo,
  QueryUStatus,
  CheckUChange,
};

class AssetStrip : public Transaction {
 public:
  AssetStrip(int index, int addr, int tryCnt, string esn, string name,
             string version,
             string insMod,  // instal mode
             shared_ptr<transfer::Channel> channel);
  void Dispose();

 public:
  json ToJson();
  json JsonDetial();

  vector<shared_ptr<ETag>> GetTags();
  string ESN();
  shared_ptr<transfer::Channel> Channel();

 protected:
  int DO() override;

 private:
  const int BulkNum = 16;
  int index;
  int addr;
  int tryCnt;
  string esn;
  string name;
  string version;
  string insMod;  // instal mode
  shared_ptr<transfer::Channel> channel;

  int collection = 0;  // 0 collect 1,stop

 private:
  StripState state = QueryESN;
  int UNum = -1;  // U number
  int timeout = 0;
  shared_ptr<ETag> etags[64] = {nullptr};
};
}  // namespace biz
}  // namespace xassets