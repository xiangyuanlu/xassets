
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <openssl/md5.h>

#include <iomanip>
#include <unistd.h>

namespace xassets {

namespace config {

namespace {

string MqttKey(const string& ip, const string& port) {
  return ip + ":" + port;
}

string MqttDeviceId(const string& ip, int protocol) {
  string sn;
  if ((access("/dev/i2c-5", F_OK) == 0) && ("127.0.0.1" == ip) &&
      (protocol == 1 || protocol == 4)) {
    sn = "99999999";
  } else {
    auto& hw = xassets::util::HwAgent::GetInstance();
    hw.GetSN(sn);
  }
  return sn + "@xassets";
}

}  // namespace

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
  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto pNode = nodeYml["Mqtt"];
  return pNode.size();
}
std::tuple<string, string, string, string> ConfigNorth::GetMqtt(int index) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto pNode = nodeYml["Mqtt"][index];
  if (pNode.IsDefined()) {
    return {pNode["ip"].as<string>(), pNode["port"].as<string>(),
            pNode["name"].as<string>(), pNode["id"].as<string>()};
  }
  return {"", "", "", ""};
}

std::vector<std::tuple<string, string, string, string>>
ConfigNorth::GetMqttList() {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  std::vector<std::tuple<string, string, string, string>> result;
  auto mqtts = nodeYml["Mqtt"];
  for (std::size_t i = 0; i < mqtts.size(); ++i) {
    auto item = mqtts[i];
    if (!item.IsDefined()) {
      continue;
    }
    auto ip = item["ip"].as<string>("");
    auto port = item["port"].as<string>("");
    if (ip.empty() || port.empty()) {
      continue;
    }
    result.emplace_back(ip, port, item["name"].as<string>(""),
                        item["id"].as<string>(""));
  }
  return result;
}

int ConfigNorth::AddMqtt(const string& ip, int port, const string& sys_name,
                         int protocol) {
  if (ip.empty() || sys_name.empty() || port <= 0 || port > 65535) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto mqtts = nodeYml["Mqtt"];
  const string portText = std::to_string(port);
  const string newKey = MqttKey(ip, portText);
  int emptyIndex = -1;

  for (std::size_t i = 0; i < mqtts.size(); ++i) {
    auto item = mqtts[i];
    auto itemIp = item["ip"].as<string>("");
    auto itemPort = item["port"].as<string>("");
    if (itemIp.empty() || itemPort.empty()) {
      if (emptyIndex < 0) {
        emptyIndex = static_cast<int>(i);
      }
      continue;
    }
    if (MqttKey(itemIp, itemPort) == newKey) {
      return -1;
    }
  }

  if (emptyIndex < 0) {
    return -1;
  }

  auto item = nodeYml["Mqtt"][emptyIndex];
  item["ip"] = ip;
  item["port"] = port;
  item["name"] = sys_name;
  item["id"] = MqttDeviceId(ip, protocol);
  nodeYml["LastSetPro"] = protocol;
  FileChange();
  Save();
  return emptyIndex;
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
  if (ip.empty() || sys_name.empty() || port <= 0 || port > 65535) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto mqtts = nodeYml["Mqtt"];
  const string newKey = MqttKey(ip, std::to_string(port));
  for (std::size_t i = 1; i < mqtts.size(); ++i) {
    auto itemIp = mqtts[i]["ip"].as<string>("");
    auto itemPort = mqtts[i]["port"].as<string>("");
    if (!itemIp.empty() && !itemPort.empty() &&
        MqttKey(itemIp, itemPort) == newKey) {
      return false;
    }
  }

  nodeYml["LastSetPro"] = protocol;
  auto pNode = nodeYml["Mqtt"][0];
  if (pNode) {
    pNode["ip"] = ip;
    pNode["name"] = sys_name;
    pNode["port"] = port;
    pNode["id"] = MqttDeviceId(ip, protocol);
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
