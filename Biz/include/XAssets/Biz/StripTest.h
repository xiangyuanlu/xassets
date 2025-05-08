//
// Created by wuzhixi on 2020/10/27.
//

#pragma once

#include <XAssets/Biz/Transfer/Channel.h>
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

using namespace std;

namespace xassets {

namespace biz {
class StripTest {
public:
  static StripTest& GetInstance();

  int Start(const string& master, const string& slave);

  bool Stop();

  int AutoAddress(const string& master, const string& slave, int addr);

  int ReadULen(const string& master, const string& slave, int addr);

  int SetULen(const string& master, const string& slave, int addr, int u_len);

  int ReadESN(const string& master, const string& slave, int addr, string& esn);

  int ReadInsMode(const string& master, const string& slave, int addr);

  int SetInsMode(const string& master, const string& slave, int addr, int ins_mode);

  int ReadUTag(const string& master, const string& slave, int addr, int u_pos, string& id);

  int SetLed(const string& master, const string& slave, int addr, int u_pos, char* status);

  int SetTopLed(const string& master, const string& slave, int addr, char* status);

  int ReadStripInfo(const string& master, const string& slave, int addr, int u_pos, string& info, int status);

  int SetStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status);

  int SetUStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status);

  int Cali(const string& master, const string& slave, int addr, int type, int pos, float& value);

  int ReadTH(const string& master, const string& slave, int addr, vector<int>& value);

  int ReadAddr(const string& master, const string& slave, int& addr);

  int SetAddr(const string& master, const string& slave, int addr_old, int addr_new);

  void handleTimeOut();

  int ReadUserTag(const string& master, const string& slave, int addr, int u_pos, string& info);

  int SetUserTag(const string& master, const string& slave, int addr, int u_pos, string& info);

  int SetDebug(const string& master, int addr, int action);

  //设置机柜信息表,可以一次设置多个,tags是jsonlist
  int SetRackInfo(const string& master, const string& slave, int addr,  const json& tags);

  int ReadLedRules(const string& master, const string& slave, int addr, string& info);

  int WriteLedRules(const string& master, const string& slave, int addr, string& info);
  int BuildReqChanAddr(int channel, int addr);
private:
  shared_ptr<transfer::Channel> channel;
  string port1;
  string port2;
  long LastTestTime;

private:
  StripTest();

  ~StripTest();

  StripTest(const StripTest&) = delete;

  StripTest& operator=(const StripTest&) = delete;

  bool CheckPort(const string& master, const string& slave);
};
}  // namespace biz
}  // namespace xassets
