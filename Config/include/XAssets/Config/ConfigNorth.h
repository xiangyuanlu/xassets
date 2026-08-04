#pragma once

#include <XAssets/Config/Config.h>

#include <tuple>
#include <vector>
namespace xassets {

namespace config {

struct MqttConfig {
  string northId;
  string ip;
  string port;
  string name;
  string id;
};

struct MqttPolicy {
  int breakPoint = 0;
  int continueTime = 24;
  int pushUnchanged = 1;
  int pushInterval = 15;
  int keepAlive = 10;
};

class ConfigNorth : public Config {
 public:
  static ConfigNorth& GetInstance();

 public:
  int GetMqttNum();
  MqttConfig GetMqtt(int index);
  std::vector<MqttConfig> GetMqttList();
  MqttPolicy GetMqttPolicy();
  int AddMqtt(const MqttConfig& mqtt, int protocol = 1);
  bool DeleteMqtt(const string& ip, int port);
  bool DeleteMqtt(const string& northId);
  void GetMqtt(string& ip, int& port, string& sys_name, string& sys_id);
  void GetNextMqtt(int index, string& ip, int& port, string& sys_name,
                   string& sys_id);
  void GetHttp(string& user, string& password);
  string GetHttpNorthId();
  void GetSDK(string& ip, int& port);
  string GetSDKNorthId();
  string GetSDK(const string& field);
  std::tuple<string, string, string, string> GetSDK();
  bool SetMqtt(const MqttConfig& mqtt, int protocol = 1);
  bool SetMqtt(const string& northId, const MqttConfig& mqtt,
               int protocol = 1);
  bool SetMqttPolicy(const MqttPolicy& policy);
  bool SetHttp(const string& user, const string& password,
               const string& northId = "");
  bool DisableHttpControl(const string& northId = "");
  bool SetSDK(const string& ip, int port, const string& northId = "");
  bool DisableSDK(const string& northId = "");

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
