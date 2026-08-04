
#include <XAssets/Config/ConfigNorth.h>
// #include <XAssets/North/CCB/CCBIOT.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/HwAgent.h>
#include <unistd.h>
#include <spdlog/spdlog.h>
#include <XAssets/Biz/XDUDManager.h>

#include <algorithm>

using namespace xassets::config;
namespace xassets {
namespace north {

NorthManager::NorthManager() {
  mosqpp::lib_init();

  auto& cfg = ConfigNorth::GetInstance();
  auto protocol = cfg.GetLastSetPro();
  ApplyMqttPolicy();

  // if (0 ==  access("/dev/i2c-5", F_OK)){
  //   std::string sn = "99999999";
  //   std::string ip = "127.0.0.1";
  //   std::string port = "6700";
  //   std::string name = "资产管理";

  //   string key = ip + ":" + port;
  //   cfg.SetMqtt(ip, std::stoi(port), name, 1);
  //   auto kemqtt = make_shared<KEMQTT>(sn + "@xassets", ip, std::stoi(port), name);
  //   mpKEMqtt[key] = kemqtt;
  // }else
  {
  if (1 == protocol || 4 == protocol) {
    auto num = cfg.GetMqttNum();
    for (int i = 0; i < num; i++) {
      AddNorth(i, protocol);
    }
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }

}
  refreshThread = std::thread(&NorthManager::RefreshWorker, this);
}

NorthManager::~NorthManager() {
  {
    std::lock_guard<std::mutex> lock(mtxRefresh);
    stopping = true;
  }
  cvRefresh.notify_one();
  if (refreshThread.joinable()) {
    refreshThread.join();
  }

  map<string, shared_ptr<KEMQTT>> clients;
  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    clients.swap(mpKEMqtt);
  }
  clients.clear();
  mosqpp::lib_cleanup();
}
NorthManager& NorthManager::GetInstance() {
  static NorthManager mng;
  return mng;
}

bool NorthManager::AddNorth(int index, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  auto cfgMqtt = cfg.GetMqtt(index);
  auto ip = cfgMqtt.ip;
  auto port = cfgMqtt.port;
  auto name = cfgMqtt.name;
  if (ip.empty() || port.empty() || name.empty()) {
    return false;
  }

  string key = ip + ":" + port;
  std::lock_guard<std::mutex> lock(mtxKEMqtt);
  if (mpKEMqtt.count(key) > 0) {
    return false;
  }

  auto client = CreateNorth(index, protocol);
  if (client == nullptr) {
    return false;
  }
  mpKEMqtt[key] = std::move(client);
  return true;
}

shared_ptr<KEMQTT> NorthManager::CreateNorth(int index, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  auto cfgMqtt = cfg.GetMqtt(index);
  auto ip = cfgMqtt.ip;
  auto port = cfgMqtt.port;
  auto name = cfgMqtt.name;
  if (ip.empty() || port.empty() || name.empty()) {
    return nullptr;
  }

  string sn;
  if ((access("/dev/i2c-5", F_OK) == 0) && ("127.0.0.1" == ip) &&
      (protocol == 1 || protocol == 4)) {
    sn = "99999999";
    cfg.SetSkip(1);
  } else {
    auto& hw = xassets::util::HwAgent::GetInstance();
#ifdef RAINBOW_C
    hw.GetRainbowCSN(sn);
#else
    hw.GetSN(sn);
#endif
  }
  if (sn.empty()) {
    sn = "88888888";
  }

  auto policy = cfg.GetMqttPolicy();
  return make_shared<KEMQTT>(
      sn + "@xassets", ip, std::stoi(port), name, policy.keepAlive,
      static_cast<std::uint8_t>(1U << index), protocol);
}

void NorthManager::UpdateNorth(const string& key, int inedx, int protocol) {
  auto& cfg = ConfigNorth::GetInstance();
  cfg.SetSkip(0);

  if (1 == protocol || 4 == protocol) {
    XDUDManager::GetInstance().BlingBling();
    RefreshNorth();
  } else if (3 == protocol) {
    // auto& ccbIOT = CCBIOT::GetInstance();
    // ccbIOT.Stop();
    // auto cfgSdk = cfg.GetSDK();
    // ccbIOT.Start(std::get<0>(cfgSdk), std::get<1>(cfgSdk), std::get<2>(cfgSdk));
  }
}

std::string NorthManager::GetStatus(const string& key) {
  shared_ptr<KEMQTT> client;
  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    auto it = mpKEMqtt.find(key);
    if (it == mpKEMqtt.end()) {
      return "NOT_FOUND";
    }
    client = it->second;
  }
  return client == nullptr ? "NOT_FOUND" : client->GetStatus();
}

void NorthManager::ApplyMqttPolicy() {
  auto& north = ConfigNorth::GetInstance();
  const int protocol = north.GetLastSetPro();
  const bool mqttEnabled = protocol == 1 || protocol == 4;
  const int count =
      mqttEnabled ? std::min(north.GetMqttNum(), 3) : 0;
  std::uint8_t northMask = 0;
  for (int i = 0; i < count; ++i) {
    auto mqtt = north.GetMqtt(i);
    if (!mqtt.ip.empty() && !mqtt.port.empty() && !mqtt.name.empty()) {
      northMask |= static_cast<std::uint8_t>(1U << i);
    }
  }

  auto policy = north.GetMqttPolicy();
  xassets::biz::MetricManager::GetInstance().ConfigureMqttPolicy(
      policy.breakPoint, policy.continueTime, policy.pushUnchanged,
      policy.pushInterval, northMask);
}

void NorthManager::RefreshNorth(bool forceReconnect) {
  {
    std::lock_guard<std::mutex> lock(mtxRefresh);
    if (stopping) {
      return;
    }
    refreshPending = true;
    forceReconnectPending = forceReconnectPending || forceReconnect;
  }
  cvRefresh.notify_one();
}

void NorthManager::RefreshWorker() {
  std::unique_lock<std::mutex> lock(mtxRefresh);
  while (!stopping) {
    cvRefresh.wait(lock, [this]() { return stopping || refreshPending; });
    if (stopping) {
      break;
    }

    cvRefresh.wait_for(lock, std::chrono::seconds(2),
                       [this]() { return stopping; });
    if (stopping) {
      break;
    }

    const bool forceReconnect = forceReconnectPending;
    refreshPending = false;
    forceReconnectPending = false;
    lock.unlock();
    ApplyMqttPolicy();
    ReconcileNorth(forceReconnect);
    lock.lock();
  }
}

void NorthManager::ReconcileNorth(bool forceReconnect) {
  auto& north = ConfigNorth::GetInstance();
  const int protocol = north.GetLastSetPro();
  const bool mqttEnabled = protocol == 1 || protocol == 4;
  const int count =
      mqttEnabled ? std::min(north.GetMqttNum(), 3) : 0;
  const int keepAlive = north.GetMqttPolicy().keepAlive;

  map<string, shared_ptr<KEMQTT>> currentClients;
  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    currentClients = mpKEMqtt;
  }

  map<string, shared_ptr<KEMQTT>> nextClients;
  for (int index = 0; index < count; ++index) {
    auto mqtt = north.GetMqtt(index);
    if (mqtt.ip.empty() || mqtt.port.empty() || mqtt.name.empty()) {
      continue;
    }

    const auto northBit = static_cast<std::uint8_t>(1U << index);
    shared_ptr<KEMQTT> current;
    for (const auto& item : currentClients) {
      if (item.second != nullptr && item.second->NorthBit() == northBit) {
        current = item.second;
        break;
      }
    }

    const int port = std::stoi(mqtt.port);
    const string key = mqtt.ip + ":" + mqtt.port;
    if (current != nullptr &&
        current->SameConnection(mqtt.ip, port, mqtt.name, northBit,
                                protocol)) {
      current->UpdateKeepAlive(keepAlive);
      if (forceReconnect) {
        current->RequestReconnect();
      }
      nextClients[key] = current;
      continue;
    }

    auto replacement = CreateNorth(index, protocol);
    if (replacement != nullptr) {
      nextClients[key] = std::move(replacement);
    } else if (current != nullptr) {
      SPDLOG_ERROR("mqtt retain old client after replacement failed bit:{}",
                   static_cast<int>(northBit));
      nextClients[current->EndpointKey()] = current;
    }
  }

  {
    std::lock_guard<std::mutex> lock(mtxKEMqtt);
    mpKEMqtt.swap(nextClients);
  }
}
}  // namespace north

}  // namespace xassets
