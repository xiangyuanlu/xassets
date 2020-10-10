#pragma once

#include <XAssets/Biz/Transfer/Channel.h>
#include <XAssets/Biz/Transfer/Transaction.h>

#include <iostream>
#include <memory>
using namespace std;
using namespace xassets::biz::transfer;
namespace xassets {
namespace biz {

class AssetStrip : public Transaction {
 public:
  AssetStrip(int id, int addr, int tryCnt, string esn, string name,
             string version,
             string insMod,  // instal mode
             shared_ptr<transfer::Channel> channel);

 protected:
  int DO() override;

 private:
  int id;
  int addr;
  int tryCnt;
  string esn;
  string name;
  string version;
  string insMod;  // instal mode
  shared_ptr<transfer::Channel> channel;
};
}  // namespace biz
}  // namespace xassets