
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <openssl/md5.h>

#include <iomanip>
#include <unistd.h>

namespace xassets {

namespace config {

ConfigNorth::ConfigNorth() {
  txApikey = "";
  PeelFile("north.yaml");
  fullPath = CurrentDir() + "/config/north.yaml";
  nodeYml = YAML::LoadFile(fullPath);

  auto pNode = nodeYml["Http"];
  if (pNode.IsDefined()) {
    txApikey = pNode["apikey"].as<string>();
    httpLimit = pNode["limit"].as<int>();
  } else {
    txApikey = "";
  }
}
ConfigNorth::~ConfigNorth() {}

ConfigNorth& ConfigNorth::GetInstance() {
  static ConfigNorth cfgNorth;
  return cfgNorth;
}

int ConfigNorth::GetMqttNum() {
  auto pNode = nodeYml["Mqtt"];
  return pNode.size();
}
std::tuple<string, string, string, string> ConfigNorth::GetMqtt(int index) {
  auto pNode = nodeYml["Mqtt"][index];
  if (pNode.IsDefined()) {
    return {pNode["ip"].as<string>(), pNode["port"].as<string>(),
            pNode["name"].as<string>(), pNode["id"].as<string>()};
  }
  return {"", "", "", ""};
}

void ConfigNorth::GetHttp(string& user, string& password) {
  auto pNode = nodeYml["Http"];
  if (pNode.IsDefined()) {
    user = pNode["user"].as<string>();
    password = pNode["psw"].as<string>();
  }
}

string ConfigNorth::GetSDK(const string& field) {
  auto pNode = nodeYml["SDK"];
  if (pNode.IsDefined()) {
    return pNode[field].as<string>();
  }

  return "";
}
void ConfigNorth::GetSDK(string& ip, int& port) {
  auto pNode = nodeYml["SDK"];
  if (pNode.IsDefined()) {
    ip = pNode["host_ip"].as<string>();
    auto str_port = pNode["port_num"].as<string>();
    if (str_port.empty()) {
      port = 0;
    } else {
      port = std::stoi(pNode["port_num"].as<string>());
    }
  } else {
    ip = "";
    port = 0;
  }
}

std::tuple<string, string, string, string> ConfigNorth::GetSDK() {
  auto pNode = nodeYml["SDK"];

  if (pNode.IsDefined()) {
    return {pNode["app_id"].as<string>(), pNode["unique_id"].as<string>(),
            pNode["platform"].as<string>(), "ASSIST"};
  }
  return {"", "", "", ""};
}

bool ConfigNorth::SetMqtt(const string& ip, int port, const string& sys_name, int protocol) {
  nodeYml["LastSetPro"] = protocol;
  auto pNode = nodeYml["Mqtt"][0];
  if (pNode) {
    pNode["ip"] = ip;
    pNode["name"] = sys_name;
    pNode["port"] = port;
    string sn;
    if ((access("/dev/i2c-5", F_OK) == 0) && ("127.0.0.1"== ip) && (1 == protocol || 4 == protocol)) {
      sn = "99999999";
    }else{
      auto& hw = xassets::util::HwAgent::GetInstance();
      hw.GetSN(sn);
    }
    pNode["id"] =
        sn +
        "@xassets";  //上层根据标识@xassets判断为资产条链接数据，进行其他业务判断
    FileChange();
    Save();
    return true;
  }
  return false;
}

string ConfigNorth::MD5Txt(string txt) {
  unsigned char result[MD5_DIGEST_LENGTH];
  MD5((unsigned char*)txt.c_str(), txt.size(), result);
  std::ostringstream sout;
  sout << std::hex << std::setfill('0');
  for (long long c : result) {
    sout << std::setw(2) << (long long)c;
  }
  return sout.str();
}
bool ConfigNorth::SetHttp(const string& user, const string& password) {
  nodeYml["LastSetPro"] = 2;
  auto pNode = nodeYml["Http"];
  if (pNode.IsDefined()) {
    pNode["user"] = user;
    pNode["psw"] = password;
    pNode["apikey"] = MD5Txt(user + password);
    txApikey = MD5Txt(user + password);

    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::SetSDK(const string& ip, int port) {
  nodeYml["LastSetPro"] = 3;
  auto pNode = nodeYml["SDK"];
  if (pNode) {
    pNode["host_ip"] = ip;
    pNode["port_num"] = std::to_string(port);
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::HttpAuth(const string& apikey) {
  if (apikey != txApikey) return false;

  return true;
}

int ConfigNorth::HttpLimit() { return httpLimit; }

int ConfigNorth::GetLastSetPro() {
  auto pNode = nodeYml["LastSetPro"];
  if (pNode.IsDefined()) {
    return pNode.as<int>();
  }
  return 1;
}

int ConfigNorth::SetSkip(int v){
  nodeYml["SkipTele"] = v;
  FileChange();
  Save();
  return 0;
}

int ConfigNorth::GetSkip(){
  auto pNode = nodeYml["SkipTele"];
  if (pNode.IsDefined()) {
    return pNode.as<int>();
  }
  return 0;
}

}  // namespace config
}  // namespace xassets
