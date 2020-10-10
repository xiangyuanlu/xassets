#pragma once

#include <iostream>

using namespace std;
namespace xassets {
namespace biz {

class AssetStrip {
 public:
  AssetStrip(int id, int addr, int tryCnt, string esn, string name,
             string version,
             string insMod,  // instal mode
             string channel);

 private:
  int id;
  int addr;
  int tryCnt;
  string esn;
  string name;
  string version;
  string insMod;  // instal mode
  string channel;
};
}  // namespace biz
}  // namespace xassets