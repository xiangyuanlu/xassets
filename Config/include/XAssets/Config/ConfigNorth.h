#pragma once

#include <XAssets/Config/Config.h>

#include <list>
#include <tuple>
#include <vector>
namespace xassets {

namespace config {

class ConfigNorth : public Config {
 public:
  static ConfigNorth& GetInstance();

 public:
  int GetMqttNum();
  std::tuple<string, string, string, string> GetMqtt(int index);
  std::vector<std::tuple<string, string, string, string>> GetMqttList();
  int AddMqtt(const string& ip, int port, const string& sys_name,
              int protocol = 1);
  void GetMqtt(string& ip, int& port, string& sys_name, string& sys_id);
  void GetNextMqtt(int index, string& ip, int& port, string& sys_name,
                   string& sys_id);
  void GetHttp(string& user, string& password);
  void GetSDK(string& ip, int& port);
  string GetSDK(const string& field);
  std::tuple<string, string, string, string> GetSDK();
  bool SetMqtt(const string& ip, int port, const string& sys_name, int protocol = 1);
  bool SetHttp(const string& user, const string& password);
  bool SetSDK(const string& ip, int port);

  bool HttpAuth(const string& apikey);
  int HttpLimit();

  string MD5Txt(string txt);

  int GetLastSetPro();

  int SetSkip(int v);
  int GetSkip();

 private:
  ConfigNorth();
  ~ConfigNorth();
  ConfigNorth(const ConfigNorth&) = delete;
  ConfigNorth& operator=(const ConfigNorth&) = delete;
  string txApikey;
  int httpLimit = 0;
  std::mutex mtxMqtt;
};
}  // namespace config
}  // namespace xassets
