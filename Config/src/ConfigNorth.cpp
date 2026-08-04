
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <openssl/md5.h>

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <unistd.h>

namespace xassets {

namespace config {

namespace {

constexpr std::size_t kMaxMqttNorths = 3;

string MqttKey(const string& ip, const string& port) {
  return ip + ":" + port;
}

MqttConfig ReadMqtt(const YAML::Node& node) {
  MqttConfig mqtt;
  if (!node.IsDefined()) {
    return mqtt;
  }

  mqtt.northId = node["north_id"].as<string>("");
  mqtt.ip = node["ip"].as<string>("");
  mqtt.port = node["port"].as<string>("");
  mqtt.name = node["name"].as<string>("");
  mqtt.id = node["id"].as<string>("");
  return mqtt;
}

bool HasMqttConfig(const YAML::Node& root) {
  auto mqtts = root["Mqtt"];
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto mqtt = ReadMqtt(mqtts[i]);
    if (!mqtt.ip.empty() && !mqtt.port.empty()) {
      return true;
    }
  }
  return false;
}

bool CanActivateProtocol(const YAML::Node& root, int protocol) {
  const int activeProtocol = root["LastSetPro"].as<int>(0);
  return activeProtocol == 0 || activeProtocol == protocol;
}

MqttPolicy ReadMqttPolicy(const YAML::Node& node) {
  MqttPolicy policy;
  if (!node.IsDefined()) {
    return policy;
  }
  policy.breakPoint = node["breakPoint"].as<int>(0);
  policy.continueTime = node["continueTime"].as<int>(24);
  if (node["pushUnchanged"].IsDefined()) {
    policy.pushUnchanged = node["pushUnchanged"].as<int>(1);
  } else {
    policy.pushUnchanged = node["pushIntervalEnable"].as<int>(1);
  }
  policy.pushInterval = node["pushInterval"].as<int>(15);
  policy.keepAlive = node["keepAlive"].as<int>(10);
  return policy;
}

bool ValidMqtt(const MqttConfig& mqtt) {
  int port = 0;
  try {
    port = std::stoi(mqtt.port);
  } catch (...) {
    return false;
  }

  return !mqtt.ip.empty() && !mqtt.name.empty() && port > 0 && port <= 65535;
}

bool ValidMqttPolicy(const MqttPolicy& policy) {
  return (policy.breakPoint == 0 || policy.breakPoint == 1) &&
         policy.continueTime > 0 &&
         (policy.pushUnchanged == 0 || policy.pushUnchanged == 1) &&
         policy.pushInterval > 0 &&
         policy.keepAlive > 0;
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

bool NorthIdExists(const YAML::Node& root, const string& northId,
                   const string& skipSection = "",
                   std::size_t skipIndex = kMaxMqttNorths) {
  if (northId.empty()) {
    return false;
  }
  auto mqtts = root["Mqtt"];
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    if (skipSection == "Mqtt" && i == skipIndex) {
      continue;
    }
    if (ReadMqtt(mqtts[i]).northId == northId) {
      return true;
    }
  }
  for (const auto& section : {"Http", "SDK"}) {
    if (skipSection == section) {
      continue;
    }
    auto node = root[section];
    if (node.IsDefined() &&
        node["north_id"].as<string>("") == northId) {
      return true;
    }
  }
  return false;
}

string GenerateNorthId(const YAML::Node& root, const string& prefix,
                       std::size_t slot) {
  const auto ticks = static_cast<std::uint64_t>(
      std::chrono::high_resolution_clock::now().time_since_epoch().count());
  const auto pid = static_cast<std::uint64_t>(getpid());
  for (std::uint64_t attempt = 0; attempt < 1024; ++attempt) {
    const std::uint64_t value =
        ticks ^ (pid << 32U) ^ (static_cast<std::uint64_t>(slot) << 16U) ^
        attempt;
    std::ostringstream id;
    id << prefix << "-" << std::hex << std::setfill('0') << std::setw(16)
       << value;
    if (!NorthIdExists(root, id.str())) {
      return id.str();
    }
  }
  return "";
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

  bool migrated = false;
  MqttPolicy policy;
  if (nodeYml["MqttPolicy"].IsDefined()) {
    if (!nodeYml["MqttPolicy"]["pushUnchanged"].IsDefined()) {
      migrated = true;
    }
    policy = ReadMqttPolicy(nodeYml["MqttPolicy"]);
  } else {
    auto oldBreakPoint = nodeYml["BreakPoint"];
    if (oldBreakPoint.IsDefined()) {
      policy.breakPoint = oldBreakPoint["mod"].as<int>(policy.breakPoint);
    }

    auto mqtts = nodeYml["Mqtt"];
    const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
    for (std::size_t i = 0; i < count; ++i) {
      auto mqtt = ReadMqtt(mqtts[i]);
      if (mqtt.ip.empty() || mqtt.port.empty()) {
        continue;
      }
      if (mqtts[i]["breakPoint"].IsDefined()) {
        policy.breakPoint =
            mqtts[i]["breakPoint"].as<int>(policy.breakPoint);
      }
      if (mqtts[i]["continueTime"].IsDefined()) {
        policy.continueTime =
            mqtts[i]["continueTime"].as<int>(policy.continueTime);
      }
      if (mqtts[i]["pushUnchanged"].IsDefined()) {
        policy.pushUnchanged =
            mqtts[i]["pushUnchanged"].as<int>(policy.pushUnchanged);
      } else if (mqtts[i]["pushIntervalEnable"].IsDefined()) {
        policy.pushUnchanged =
            mqtts[i]["pushIntervalEnable"].as<int>(policy.pushUnchanged);
      }
      if (mqtts[i]["pushInterval"].IsDefined()) {
        policy.pushInterval =
            mqtts[i]["pushInterval"].as<int>(policy.pushInterval);
      }
      if (mqtts[i]["keepAlive"].IsDefined()) {
        policy.keepAlive = mqtts[i]["keepAlive"].as<int>(policy.keepAlive);
      }
    }
    migrated = true;
  }

  if (!ValidMqttPolicy(policy)) {
    policy = MqttPolicy{};
    migrated = true;
  }

  auto policyNode = nodeYml["MqttPolicy"];
  policyNode["breakPoint"] = policy.breakPoint;
  policyNode["continueTime"] = policy.continueTime;
  policyNode["pushUnchanged"] = policy.pushUnchanged;
  policyNode["pushInterval"] = policy.pushInterval;
  policyNode["keepAlive"] = policy.keepAlive;
  migrated = policyNode.remove("pushIntervalEnable") || migrated;

  auto mqtts = nodeYml["Mqtt"];
  while (mqtts.size() < kMaxMqttNorths) {
    YAML::Node item;
    item["north_id"] = "";
    item["ip"] = "";
    item["port"] = "";
    item["name"] = "";
    item["id"] = "";
    mqtts.push_back(item);
    migrated = true;
  }
  for (std::size_t i = 0; i < mqtts.size(); ++i) {
    migrated = mqtts[i].remove("breakPoint") || migrated;
    migrated = mqtts[i].remove("continueTime") || migrated;
    migrated = mqtts[i].remove("pushUnchanged") || migrated;
    migrated = mqtts[i].remove("pushIntervalEnable") || migrated;
    migrated = mqtts[i].remove("pushInterval") || migrated;
    migrated = mqtts[i].remove("keepAlive") || migrated;
  }
  const std::size_t mqttCount = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < mqttCount; ++i) {
    auto mqtt = ReadMqtt(mqtts[i]);
    if (mqtt.ip.empty() || mqtt.port.empty()) {
      if (!mqtts[i]["north_id"].IsDefined() ||
          !mqtts[i]["north_id"].as<string>("").empty()) {
        mqtts[i]["north_id"] = "";
        migrated = true;
      }
      continue;
    }
    if (mqtt.northId.empty() ||
        NorthIdExists(nodeYml, mqtt.northId, "Mqtt", i)) {
      mqtts[i]["north_id"] = GenerateNorthId(nodeYml, "mqtt", i);
      migrated = true;
    }
  }
  for (const auto& north :
       {std::make_tuple("Http", "http", kMaxMqttNorths),
        std::make_tuple("SDK", "sdk", kMaxMqttNorths + 1)}) {
    const string section = std::get<0>(north);
    auto node = nodeYml[section];
    if (!node.IsDefined()) {
      continue;
    }
    const string northId = node["north_id"].as<string>("");
    if (northId.empty() ||
        NorthIdExists(nodeYml, northId, section)) {
      node["north_id"] =
          GenerateNorthId(nodeYml, std::get<1>(north), std::get<2>(north));
      migrated = true;
    }
  }
  if (mqtts.size() > kMaxMqttNorths) {
    YAML::Node limited;
    for (std::size_t i = 0; i < kMaxMqttNorths; ++i) {
      limited.push_back(mqtts[i]);
    }
    nodeYml["Mqtt"] = limited;
    migrated = true;
  }
  if (migrated) {
    FileChange();
    Save();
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
  return static_cast<int>(std::min(pNode.size(), kMaxMqttNorths));
}
MqttConfig ConfigNorth::GetMqtt(int index) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (index < 0 || static_cast<std::size_t>(index) >= kMaxMqttNorths) {
    return MqttConfig{};
  }
  return ReadMqtt(nodeYml["Mqtt"][index]);
}

std::vector<MqttConfig> ConfigNorth::GetMqttList() {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  std::vector<MqttConfig> result;
  auto mqtts = nodeYml["Mqtt"];
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto mqtt = ReadMqtt(mqtts[i]);
    if (mqtt.ip.empty() || mqtt.port.empty()) {
      continue;
    }
    result.push_back(mqtt);
  }
  return result;
}

MqttPolicy ConfigNorth::GetMqttPolicy() {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  return ReadMqttPolicy(nodeYml["MqttPolicy"]);
}

int ConfigNorth::AddMqtt(const MqttConfig& mqtt, int protocol) {
  if (!ValidMqtt(mqtt)) {
    return -1;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (!CanActivateProtocol(nodeYml, protocol)) {
    return -1;
  }
  auto mqtts = nodeYml["Mqtt"];
  const string newKey = MqttKey(mqtt.ip, mqtt.port);
  int emptyIndex = -1;

  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto item = ReadMqtt(mqtts[i]);
    if (item.ip.empty() || item.port.empty()) {
      if (emptyIndex < 0) {
        emptyIndex = static_cast<int>(i);
      }
      continue;
    }
    if (MqttKey(item.ip, item.port) == newKey) {
      return -1;
    }
  }

  if (emptyIndex < 0) {
    return -1;
  }

  auto item = nodeYml["Mqtt"][emptyIndex];
  item["north_id"] = GenerateNorthId(nodeYml, "mqtt", emptyIndex);
  if (item["north_id"].as<string>("").empty()) {
    return -1;
  }
  item["ip"] = mqtt.ip;
  item["port"] = mqtt.port;
  item["name"] = mqtt.name;
  item["id"] = MqttDeviceId(mqtt.ip, protocol);
  nodeYml["LastSetPro"] = protocol;
  FileChange();
  Save();
  return emptyIndex;
}

bool ConfigNorth::DeleteMqtt(const string& ip, int port) {
  if (ip.empty() || port <= 0 || port > 65535) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto mqtts = nodeYml["Mqtt"];
  const string key = MqttKey(ip, std::to_string(port));
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto mqtt = ReadMqtt(mqtts[i]);
    if (MqttKey(mqtt.ip, mqtt.port) != key) {
      continue;
    }

    auto pNode = nodeYml["Mqtt"][i];
    pNode["north_id"] = "";
    pNode["ip"] = "";
    pNode["port"] = "";
    pNode["name"] = "";
    pNode["id"] = "";
    if (!HasMqttConfig(nodeYml)) {
      const int protocol = nodeYml["LastSetPro"].as<int>(0);
      if (protocol == 1 || protocol == 4) {
        nodeYml["LastSetPro"] = 0;
      }
    }
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::DeleteMqtt(const string& northId) {
  if (northId.empty()) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto mqtts = nodeYml["Mqtt"];
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto mqtt = ReadMqtt(mqtts[i]);
    if (mqtt.northId != northId) {
      continue;
    }

    auto pNode = nodeYml["Mqtt"][i];
    pNode["north_id"] = "";
    pNode["ip"] = "";
    pNode["port"] = "";
    pNode["name"] = "";
    pNode["id"] = "";
    if (!HasMqttConfig(nodeYml)) {
      const int protocol = nodeYml["LastSetPro"].as<int>(0);
      if (protocol == 1 || protocol == 4) {
        nodeYml["LastSetPro"] = 0;
      }
    }
    FileChange();
    Save();
    return true;
  }
  return false;
}

void ConfigNorth::GetHttp(string& user, string& password) {
  auto pNode = nodeYml["Http"];
  if (pNode.IsDefined()) {
    user = pNode["user"].as<string>();
    password = pNode["psw"].as<string>();
  }
}

string ConfigNorth::GetHttpNorthId() {
  return nodeYml["Http"]["north_id"].as<string>("");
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

string ConfigNorth::GetSDKNorthId() {
  return nodeYml["SDK"]["north_id"].as<string>("");
}

std::tuple<string, string, string, string> ConfigNorth::GetSDK() {
  auto pNode = nodeYml["SDK"];

  if (pNode.IsDefined()) {
    return {pNode["app_id"].as<string>(), pNode["unique_id"].as<string>(),
            pNode["platform"].as<string>(), "ASSIST"};
  }
  return {"", "", "", ""};
}

bool ConfigNorth::SetMqtt(const MqttConfig& mqtt, int protocol) {
  if (!ValidMqtt(mqtt)) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (!CanActivateProtocol(nodeYml, protocol)) {
    return false;
  }
  auto mqtts = nodeYml["Mqtt"];
  const string key = MqttKey(mqtt.ip, mqtt.port);
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  for (std::size_t i = 0; i < count; ++i) {
    auto item = ReadMqtt(mqtts[i]);
    if (MqttKey(item.ip, item.port) != key) {
      continue;
    }

    auto pNode = nodeYml["Mqtt"][i];
    pNode["ip"] = mqtt.ip;
    pNode["name"] = mqtt.name;
    pNode["port"] = mqtt.port;
    pNode["id"] = MqttDeviceId(mqtt.ip, protocol);
    nodeYml["LastSetPro"] = protocol;
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::SetMqtt(const string& northId, const MqttConfig& mqtt,
                          int protocol) {
  if (northId.empty() || !ValidMqtt(mqtt)) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (!CanActivateProtocol(nodeYml, protocol)) {
    return false;
  }
  auto mqtts = nodeYml["Mqtt"];
  const std::size_t count = std::min(mqtts.size(), kMaxMqttNorths);
  int targetIndex = -1;
  for (std::size_t i = 0; i < count; ++i) {
    if (ReadMqtt(mqtts[i]).northId == northId) {
      targetIndex = static_cast<int>(i);
      break;
    }
  }
  if (targetIndex < 0) {
    return false;
  }

  const string newKey = MqttKey(mqtt.ip, mqtt.port);
  for (std::size_t i = 0; i < count; ++i) {
    if (static_cast<int>(i) == targetIndex) {
      continue;
    }
    auto item = ReadMqtt(mqtts[i]);
    if (!item.ip.empty() && !item.port.empty() &&
        MqttKey(item.ip, item.port) == newKey) {
      return false;
    }
  }

  auto pNode = nodeYml["Mqtt"][targetIndex];
  pNode["ip"] = mqtt.ip;
  pNode["name"] = mqtt.name;
  pNode["port"] = mqtt.port;
  pNode["id"] = MqttDeviceId(mqtt.ip, protocol);
  nodeYml["LastSetPro"] = protocol;
  FileChange();
  Save();
  return true;
}

bool ConfigNorth::SetMqttPolicy(const MqttPolicy& policy) {
  if (!ValidMqttPolicy(policy)) {
    return false;
  }

  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto pNode = nodeYml["MqttPolicy"];
  pNode["breakPoint"] = policy.breakPoint;
  pNode["continueTime"] = policy.continueTime;
  pNode["pushUnchanged"] = policy.pushUnchanged;
  pNode.remove("pushIntervalEnable");
  pNode["pushInterval"] = policy.pushInterval;
  pNode["keepAlive"] = policy.keepAlive;
  FileChange();
  Save();
  return true;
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
bool ConfigNorth::SetHttp(const string& user, const string& password,
                          const string& northId) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (!CanActivateProtocol(nodeYml, 2) || HasMqttConfig(nodeYml)) {
    return false;
  }
  auto pNode = nodeYml["Http"];
  if (pNode.IsDefined() &&
      (northId.empty() ||
       pNode["north_id"].as<string>("") == northId)) {
    nodeYml["LastSetPro"] = 2;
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

bool ConfigNorth::DisableHttpControl(const string& northId) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto pNode = nodeYml["Http"];
  if (!pNode.IsDefined() ||
      (!northId.empty() &&
       pNode["north_id"].as<string>("") != northId)) {
    return false;
  }
  if (nodeYml["LastSetPro"].as<int>(0) == 2) {
    nodeYml["LastSetPro"] = 0;
  }
  FileChange();
  Save();
  return true;
}

bool ConfigNorth::SetSDK(const string& ip, int port,
                         const string& northId) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  if (!CanActivateProtocol(nodeYml, 3) || HasMqttConfig(nodeYml)) {
    return false;
  }
  auto pNode = nodeYml["SDK"];
  if (pNode &&
      (northId.empty() ||
       pNode["north_id"].as<string>("") == northId)) {
    nodeYml["LastSetPro"] = 3;
    pNode["host_ip"] = ip;
    pNode["port_num"] = std::to_string(port);
    FileChange();
    Save();
    return true;
  }
  return false;
}

bool ConfigNorth::DisableSDK(const string& northId) {
  std::lock_guard<std::mutex> lock(mtxMqtt);
  auto pNode = nodeYml["SDK"];
  if (!pNode.IsDefined() ||
      (!northId.empty() &&
       pNode["north_id"].as<string>("") != northId)) {
    return false;
  }
  if (nodeYml["LastSetPro"].as<int>(0) == 3) {
    nodeYml["LastSetPro"] = 0;
  }
  FileChange();
  Save();
  return true;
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
