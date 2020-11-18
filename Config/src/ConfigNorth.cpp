
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Util/HwAgent.h>


namespace xassets {

namespace config {

ConfigNorth::ConfigNorth() {
  PeelFile("north.yaml");
  fullPath = CurrentDir() + "/config/north.yaml";
  nodeYml = YAML::LoadFile(fullPath);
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
  auto pNode = nodeYml["Http"][0];
  if (pNode) {
    user = pNode["user"].as<string>();
    password = pNode["psw"].as<string>();
  }
}

void ConfigNorth::ConfigNorth::GetSDK(string& ip, int& port) {
  auto pNode = nodeYml["SDK"][0];
  if (pNode.IsDefined()) {
    ip = pNode["ip"].as<string>();
    port = pNode["port"].as<int>();
  } else {
    ip = "";
    port = 0;
  }
}

bool ConfigNorth::SetMqtt(const string& ip, int port, const string& sys_name) {
  auto pNode = nodeYml["Mqtt"][0];
  if (pNode) {
    pNode["ip"] = ip;
    pNode["name"] = sys_name;
    pNode["port"] = port;
    string sn;
    auto& hw = xassets::util::HwAgent::GetInstance();
    hw.GetSN(sn);
    pNode["id"] = sn;
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::SetHttp(const string& user, const string& password) {
  auto pNode = nodeYml["Http"][0];
  if (pNode.IsDefined()) {
    pNode["user"] = user;
    pNode["psw"] = password;
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::SetSDK(const string& ip, int port) {
  auto pNode = nodeYml["SDK"][0];
  if (pNode) {
    pNode["ip"] = ip;
    pNode["port"] = port;
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::ConfigNorth::HttpAuth(const string& user,
                                        const string& password) {
  auto pNode = nodeYml["Http"][0];
  if (pNode) {
    string t_user = pNode["user"].as<string>();
    string t_password = pNode["psw"].as<string>();

    if (user == t_user && password == t_password) {
      return true;
    }
    return false;
  }
  return true;
}

}  // namespace config
}  // namespace xassets
