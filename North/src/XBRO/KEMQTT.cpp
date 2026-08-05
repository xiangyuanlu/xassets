#include <North/src/Protobuf/XLink.pb.h>
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Config/ConfigMetricId.h>
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/North/XBRO/KEMQTT.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Util/UtilString.h>
#include <spdlog/spdlog.h>

#include <cinatra/nlohmann_json.hpp>
#include <future>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

using json = nlohmann::json;
using namespace xassets::config;

namespace xassets {

namespace north {

namespace {

constexpr std::size_t kReplayBatchSize = 128;
std::mutex replayMutex;

}  // namespace

KEMQTT::KEMQTT(string cid, string h, int p, string name, int keepAlive,
               std::uint8_t northBit, int protocol)
    : mosqpp::mosquittopp(cid.c_str()),
      hostConfig(h),
      port(p),
      name(name),
      keepAlive(keepAlive),
      protocol(protocol),
      northBit(northBit) {
  xassets::util::UtilString utilStr;
  SPDLOG_INFO("north mqtt create cid:{} host:{} port:{} name:{} keepAlive:{} "
              "northBit:{}",
              cid, h, p, name, keepAlive, static_cast<int>(northBit));

  auto hts = utilStr.splitString(h, ",");

  if (hts.size() <= 1) {
    hts = utilStr.splitString(h, ";");
    if (hts.size() <= 1) {
      hts = utilStr.splitString(h, ":");
    }
  }

  for (auto &&ip : hts) {
    if (!ip.empty()) {
      hosts.push_back(ip);
    }
  }
  if (hosts.empty()) {
    hosts.push_back(h);
  }

  sendAllTele = true;
  isFirstSendAllTele = true;
  SN = cid;
  topicReg = "mrpc/response/" + SN + "/xbt.v2.SouthCtrl/Register";
  topicPush = "xlink/v1/" + SN + "/bizmod.UpSide/PushValue";
  topicResource = "xlink/v1/" + SN + "/bizmod.UpSide/PushResource";
  topicSetMetric = "mrpc/request/" + SN + "/bizmod.DownSide/SetValue/";
  topSetMetricResp = "mrpc/response/" + SN + "/bizmod.DownSide/SetValue/";
  topicGetTele = "mrpc/request/" + SN + "/bizmod.DownSide/GetResource/";
  topGetTeleResp = "mrpc/response/" + SN + "/bizmod.DownSide/GetResource/";
  topicExecCommand = "mrpc/request/" + SN + "/bizmod.DownSide/ExecCommand/";

  xassets::RootAttributes ra;
  ra.set_device_id(cid.c_str());
  ra.set_name(name.c_str());
#ifdef RAINBOW_C
  ra.set_addr("127.0.0.1");
  ra.set_hardware_info("RB-C3214-I1012-D");
#else
  if (access("/dev/i2c-5", F_OK) == 0 && "127.0.0.1" == h){
    SPDLOG_INFO("north mqtt ra set_addr 127.0.0.1"); 
    ra.set_addr("127.0.0.1");
    ra.set_hardware_info("RB-C02PRO");
  }else{
    if (xassets::util::Network::GetBondStatus()) {
      string ip_addr = xassets::util::Network::GetIpByName("bond0");
      SPDLOG_INFO("north mqtt ra set bond0 ip_addr:{0}", ip_addr);
      ra.set_addr(ip_addr);
    } else {
      string ip_addr = xassets::util::Network::GetIpByName("eth0");
      SPDLOG_INFO("north mqtt ra set eth0 ip_addr:{0}", ip_addr);
      ra.set_addr(ip_addr);
    }

    if (access("/dev/i2c-5", F_OK) == 0){
      ra.set_hardware_info("RB-C02PRO");
    }else{
      ra.set_hardware_info("FAU-A3000-I0404-Dx");
    }
  }
#endif

  password = ra.SerializeAsString();
  // client_id
  username_pw_set("register", password.c_str());
  int connectRc =
      connect_async(hosts[hostIndex].c_str(), port, this->keepAlive.load());
  int loopRc = loop_start();
  if (connectRc != MOSQ_ERR_SUCCESS || loopRc != MOSQ_ERR_SUCCESS) {
    SPDLOG_ERROR("mqtt start failed host:{}:{} connect_rc:{} loop_rc:{}",
                 hosts[hostIndex], port, connectRc, loopRc);
  }
  trdMonitor = std::thread(&KEMQTT::Monitor, this);
}

KEMQTT::~KEMQTT() {
  SPDLOG_INFO("north mqtt distruct cid:{0} name:{1} port:{2}", SN, name, port);
  running = false;
  connectStatus = false;
  regOK = false;

  std::thread publisher;
  {
    std::unique_lock<std::mutex> lock(mtxPublisher);
    if (trdPublish.joinable() &&
        !cvPublisherStopped.wait_for(
            lock, std::chrono::seconds(2),
            [this]() { return publisherStopped; })) {
      SPDLOG_CRITICAL("mqtt publisher stop timeout cid:{}", SN);
      ::_exit(71);
    }
    if (trdPublish.joinable()) {
      publisher = std::move(trdPublish);
    }
  }
  if (publisher.joinable()) {
    publisher.join();
  }
  if (trdMonitor.joinable()) {
    trdMonitor.join();
  }
  StopLoopWithDeadline("destructor");

#ifdef MQTT_BREAKCACHE
  string filePath =
      "/xbrother/data/mqttCache/" + hosts[hostIndex] + ":" + to_string(port);
  unlink(filePath.c_str());
#endif
}

bool KEMQTT::SameConnection(const string& host, int valuePort,
                            const string& valueName,
                            std::uint8_t valueNorthBit,
                            int valueProtocol) const {
  return hostConfig == host && port == valuePort && name == valueName &&
         northBit == valueNorthBit && protocol == valueProtocol;
}

std::uint8_t KEMQTT::NorthBit() const {
  return northBit;
}

std::string KEMQTT::EndpointKey() const {
  return hostConfig + ":" + std::to_string(port);
}

void KEMQTT::UpdateKeepAlive(int value) {
  if (keepAlive.exchange(value) != value) {
    RequestReconnect();
  }
}

void KEMQTT::RequestReconnect() {
  reconnectRequested = true;
}

std::string KEMQTT::GetStatus() const {
  if (!running.load()) {
    return "STOPPED";
  }
  if (connectStatus.load() && regOK.load()) {
    return "CONNECTED";
  }
  if (connectStatus.load()) {
    return "REGISTERING";
  }
  return "DISCONNECTED";
}

void KEMQTT::StartPublisher() {
  std::lock_guard<std::mutex> lock(mtxPublisher);
  if (!running.load() || trdPublish.joinable()) {
    return;
  }
  mq = MetricManager::GetInstance().AddMetricQueue();
  if (mq != nullptr) {
    publisherStopped = false;
    trdPublish = std::thread(&KEMQTT::MetricPublish, this);
  }
}

int KEMQTT::StopLoopWithDeadline(const char* reason) {
  std::promise<std::pair<int, int>> result;
  auto future = result.get_future();
  std::thread stopper([this, &result]() {
    const int disconnectRc = disconnect();
    const int stopRc = loop_stop(false);
    result.set_value({disconnectRc, stopRc});
  });
  if (future.wait_for(std::chrono::seconds(5)) !=
      std::future_status::ready) {
    SPDLOG_CRITICAL("mqtt loop stop timeout cid:{} reason:{}", SN, reason);
    ::_exit(70);
  }
  const auto resultCodes = future.get();
  stopper.join();
  if (resultCodes.first != MOSQ_ERR_SUCCESS &&
      resultCodes.first != MOSQ_ERR_NO_CONN) {
    SPDLOG_WARN("mqtt disconnect failed cid:{} reason:{} rc:{}", SN, reason,
                resultCodes.first);
  }
  return resultCodes.second;
}

bool KEMQTT::SocketIsStale() const {
  if (!connectStatus.load()) {
    return false;
  }

  const int fd = const_cast<KEMQTT*>(this)->socket();
  if (fd < 0) {
    return true;
  }

  struct tcp_info info {};
  socklen_t length = sizeof(info);
  if (getsockopt(fd, IPPROTO_TCP, TCP_INFO, &info, &length) != 0) {
    return false;
  }
  return info.tcpi_state != TCP_ESTABLISHED;
}

void KEMQTT::ReconnectCurrentHost(const char* reason) {
  connectStatus = false;
  PersistInFlightMetrics();
  const int reconnectRc = reconnect_async();
  SPDLOG_INFO("mqtt reconnect current host:{}:{} reason:{} rc:{}",
              hosts[hostIndex], port, reason, reconnectRc);
}

void KEMQTT::RestartConnection(bool preserveRegistration) {
  connectStatus = false;
  if (!preserveRegistration) {
    regOK = false;
  }
  PersistInFlightMetrics();

  std::this_thread::sleep_for(20ms);
  const int stopRc = StopLoopWithDeadline("reconnect");
  if (stopRc != MOSQ_ERR_SUCCESS && stopRc != MOSQ_ERR_INVAL) {
    SPDLOG_WARN("mqtt loop stop failed rc:{}", stopRc);
  }
  if (!running.load()) {
    return;
  }

  const int initRc = reinitialise(SN.c_str(), true);
  int authRc = MOSQ_ERR_INVAL;
  int connectRc = MOSQ_ERR_INVAL;
  int loopRc = MOSQ_ERR_INVAL;
  if (initRc == MOSQ_ERR_SUCCESS) {
    const char* username =
        preserveRegistration ? token.c_str() : "register";
    authRc = username_pw_set(username, password.c_str());
    connectRc =
        connect_async(hosts[hostIndex].c_str(), port, keepAlive.load());
    loopRc = loop_start();
  }
  SPDLOG_INFO(
      "mqtt reinitialise host:{}:{} preserve_registration:{} stop_rc:{} "
      "init_rc:{} auth_rc:{} connect_rc:{} loop_rc:{}",
      hosts[hostIndex], port, preserveRegistration, stopRc, initRc, authRc,
      connectRc, loopRc);
}

void KEMQTT::Monitor() {
  int failoverTicks = 0;
  int connectionRetryTicks = 0;
  while (running.load()) {
    std::this_thread::sleep_for(500ms);
    if (!running.load()) {
      break;
    }

    const bool requested = reconnectRequested.exchange(false);
    const bool registrationReconnect =
        registrationReconnectRequested.exchange(false);
    const bool stale = SocketIsStale();
    const bool failoverCandidate =
        !connectStatus.load() && !authenticationRejected.load() &&
        hosts.size() > 1;
    failoverTicks = failoverCandidate ? failoverTicks + 1 : 0;
    const bool failover = failoverTicks > 2 * 30;
    const bool connectionRetryCandidate = !connectStatus.load();
    connectionRetryTicks =
        connectionRetryCandidate ? connectionRetryTicks + 1 : 0;
    const bool connectionRetry = connectionRetryTicks >= 2 * 5;
    if (registrationReconnect) {
      RestartConnection(true);
      failoverTicks = 0;
      connectionRetryTicks = 0;
      continue;
    }
    if (!requested && !stale && !failover && !connectionRetry) {
      continue;
    }

    if (stale) {
      SPDLOG_ERROR("mqtt stale socket detected host:{}:{}",
                   hosts[hostIndex], port);
    }
    if (connectionRetry && authenticationRejected.load()) {
      SPDLOG_WARN("mqtt authentication retry host:{}:{}",
                  hosts[hostIndex], port);
    }
    if ((stale || connectionRetry) && !requested && !failover) {
      const char* reason =
          stale ? "stale"
                : (authenticationRejected.load() ? "authentication"
                                                 : "disconnected");
      ReconnectCurrentHost(reason);
      connectionRetryTicks = 0;
      continue;
    }
    if (failover) {
      hostIndex = (hostIndex + 1) % hosts.size();
    }
    RestartConnection();
    failoverTicks = 0;
    connectionRetryTicks = 0;
  }
}
void KEMQTT::MetricPublish() {
  int teleCount = 0;
  auto &cfgCcbModel = ConfigMetricId::GetInstance();
  auto sendTeles = [&](std::vector<shared_ptr<Telemetry>> &teles) {
    if (teles.empty() == false) {
      xassets::ResourceBundle rb;

      int num = 0;
      for (auto t : teles) {
        auto r = rb.add_resources();
        r->set_parent_id(t->PID());
        if (4 == protocol) {
          string idx_id = "";
          if (t->PID() == "0_001") {
            idx_id = cfgCcbModel.GetModel(t->ID());
          } else {
            idx_id = cfgCcbModel.GetModel(t->StdID());
          }
          if (t->PID() == "project_root") {
            r->set_resource_id(t->ID());
          } else {
            r->set_resource_id(t->PID() + "_" + idx_id);
          }
          r->set_attributes(t->Attribute(idx_id));
        } else {
          r->set_resource_id(t->ID());
          r->set_attributes(t->Attribute());
        }
        r->set_version(std::time(nullptr));
        // SPDLOG_TRACE("mqtt teleme rid:{0}, pid:{1}, v3r5id:{2}, name:{3} ",  t->ID(), t->PID(), t->IDV3r5(), t->Name());
        if (t->IsDel() == 1) {
          teleCount--;
          r->set_deleted(1);
        } else {
          teleCount++;
        }
        num++;
        if (num > 1000) {
          auto size = rb.ByteSize();
          if (size >= sizeof(buffer)) {
            SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
          } else {
            rb.SerializeToArray(buffer, size);
#ifdef MQTT_BREAKCACHE
            if (connectStatus && regOK) {
#endif
              int rc = publish(NULL, topicResource.c_str(), size, buffer, 1);
              SPDLOG_DEBUG("mqtt publish rc:{0} message :{1} bytes", rc, size);
#ifdef MQTT_BREAKCACHE
            } else {
              WriteResourceToFile(buffer, size);
            }
#endif
          }
          rb.clear_resources();
          num = 0;
        }
      }
      auto size = rb.ByteSize();
      if (size >= sizeof(buffer)) {
        SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
      } else {
        rb.SerializeToArray(buffer, size);
#ifdef MQTT_BREAKCACHE
        if (connectStatus && regOK) {
#endif
          int rc = publish(NULL, topicResource.c_str(), size, buffer, 1);
          SPDLOG_DEBUG("mqtt publish rc:{0} message :{1} bytes", rc, size);
#ifdef MQTT_BREAKCACHE
        } else {
          WriteResourceToFile(buffer, size);
        }
#endif
      }
      SPDLOG_DEBUG("mqtt publish tele count:{0}", teleCount);
    }
  };

  while (running.load()) {
    std::this_thread::sleep_for(5ms);
    if (!running.load()) {
      break;
    }
    if (!connectStatus.load() || !regOK.load()) {
      mq->GetTelemetry();
      auto metrics = mq->GetMetrics();
      MetricManager::GetInstance().PersistMetricsForNorth(northBit, metrics);
      continue;
    }

    if (sendAllTele.exchange(false)) {
#ifdef MQTT_BREAKCACHE
      if (!isFirstSendAllTele.load()) {
        ReadResourceSendNorth();
      } else {
#endif
        teleCount = 0;
        publish(NULL, (topicResource + "/Xdr-Resource-Full-Dose").c_str(), 0,
                nullptr, 0);

        auto teleAll = MetricManager::GetInstance().GetAllTelemetry();
        sendTeles(teleAll);

        publish(NULL, (topicResource + "/EOF").c_str(), 0, nullptr, 0);
        isFirstSendAllTele = false;
        SPDLOG_DEBUG("send all tele, tele num:{0}", teleCount);
#ifdef MQTT_BREAKCACHE
        string filePath = "/xbrother/data/mqttCache/" + hosts[hostIndex] + ":" +
                          to_string(port);
        unlink(filePath.c_str());
      }
#endif

      MetricManager::GetInstance().PushAllMetric(mq);
    }
    auto teles = mq->GetTelemetry();
    auto metrics = mq->GetMetrics();
    if (!connectStatus.load() || !regOK.load()) {
      MetricManager::GetInstance().PersistMetricsForNorth(northBit, metrics);
      continue;
    }
    sendTeles(teles);
    if (!metrics.empty()) {
      PublishMetrics(metrics, protocol);
    }
    ReplayPending(protocol);
  }
  {
    std::lock_guard<std::mutex> lock(mtxPublisher);
    publisherStopped = true;
  }
  cvPublisherStopped.notify_all();
}

void KEMQTT::PublishMetrics(
    const std::vector<shared_ptr<Metric>>& metrics, int protocol) {
  auto publishBundle = [&](xassets::ValpkgBundle& bundle,
                           std::vector<std::uint64_t>& deliveryIds,
                           std::vector<shared_ptr<Metric>>& bundleMetrics) {
    if (bundle.valpkgs_size() == 0) {
      return;
    }

    auto size = bundle.ByteSize();
    if (size >= sizeof(buffer)) {
      SPDLOG_ERROR("mqtt message too big:{} bytes", size);
      return;
    }

    bundle.SerializeToArray(buffer, size);
    int mid = 0;
    int rc = MOSQ_ERR_UNKNOWN;
    {
      std::lock_guard<std::mutex> lock(mtxPublishAck);
      rc = publish(&mid, topicPush.c_str(), size, buffer, 1);
      if (rc == MOSQ_ERR_SUCCESS && !deliveryIds.empty()) {
        publishDeliveries[mid] = deliveryIds;
        publishMetrics[mid] = bundleMetrics;
        inFlightDeliveries.insert(deliveryIds.begin(), deliveryIds.end());
      }
    }

    if (rc == MOSQ_ERR_SUCCESS) {
      SPDLOG_DEBUG("mqtt publish message:{} bytes mid:{} metrics:{}", size,
                   mid, bundle.valpkgs_size());
    } else {
      SPDLOG_ERROR("mqtt metric publish failed rc:{} metrics:{}", rc,
                   bundle.valpkgs_size());
      MetricManager::GetInstance().PersistMetricsForNorth(northBit,
                                                          bundleMetrics);
    }
  };

  xassets::ValpkgBundle bundle;
  std::vector<std::uint64_t> deliveryIds;
  std::vector<shared_ptr<Metric>> bundleMetrics;
  int count = 0;
  for (const auto& metric : metrics) {
    if (metric == nullptr) {
      continue;
    }

    auto valpkg = bundle.add_valpkgs();
    if (4 == protocol) {
      valpkg->set_resource_id(metric->GetIndexId());
    } else {
      valpkg->set_resource_id(metric->ID());
    }
    valpkg->set_timestamp(metric->Time());
    valpkg->set_status(metric->State());
    valpkg->set_value(metric->ValueTxt());

    string valueType = metric->valueType();
    if ("float" == valueType) {
      double value = 0.0;
      try {
        value = std::stod(metric->ValueTxt());
      } catch (...) {
      }
      valpkg->set_val(value);
    } else if ("int" == valueType) {
      int value = 0;
      try {
        value = std::stoi(metric->ValueTxt());
        string fullId = metric->GetFullId();
        if (4 == protocol &&
            fullId.find("_2_10_0") != std::string::npos) {
          SPDLOG_TRACE("comm_spot trans idx_id:{} val:{} full:{}",
                       metric->GetIndexId(), metric->ValueTxt(), fullId);
          value++;
          valpkg->set_value(std::to_string(value));
        }
      } catch (...) {
      }
      valpkg->set_val(static_cast<double>(value));
    } else {
      valpkg->set_str(metric->ValueTxt());
    }

    if (metric->DeliveryId() != 0) {
      deliveryIds.push_back(metric->DeliveryId());
    }
    bundleMetrics.push_back(metric);
    count++;
    if (count >= 1000) {
      publishBundle(bundle, deliveryIds, bundleMetrics);
      bundle.clear_valpkgs();
      deliveryIds.clear();
      bundleMetrics.clear();
      count = 0;
    }
  }
  publishBundle(bundle, deliveryIds, bundleMetrics);
}

void KEMQTT::ReplayPending(int protocol) {
  if (!connectStatus || !regOK) {
    return;
  }

  std::unique_lock<std::mutex> replayLock(replayMutex, std::try_to_lock);
  if (!replayLock.owns_lock()) {
    return;
  }

  {
    std::lock_guard<std::mutex> lock(mtxPublishAck);
    if (inFlightDeliveries.size() >= kReplayBatchSize) {
      return;
    }
  }

  auto pending =
      MetricManager::GetInstance().GetPendingMetrics(northBit,
                                                     kReplayBatchSize);
  std::vector<shared_ptr<Metric>> replay;
  replay.reserve(kReplayBatchSize);
  {
    std::lock_guard<std::mutex> lock(mtxPublishAck);
    for (const auto& metric : pending) {
      if (metric != nullptr &&
          inFlightDeliveries.count(metric->DeliveryId()) == 0) {
        replay.push_back(metric);
        if (replay.size() >= kReplayBatchSize) {
          break;
        }
      }
    }
  }
  if (!replay.empty()) {
    PublishMetrics(replay, protocol);
  }
}

void KEMQTT::PersistInFlightMetrics() {
  std::vector<shared_ptr<Metric>> metrics;
  {
    std::lock_guard<std::mutex> lock(mtxPublishAck);
    for (const auto& item : publishMetrics) {
      metrics.insert(metrics.end(), item.second.begin(), item.second.end());
    }
    publishDeliveries.clear();
    publishMetrics.clear();
    inFlightDeliveries.clear();
  }
  MetricManager::GetInstance().PersistMetricsForNorth(northBit, metrics);
}

void KEMQTT::on_connect(int rc) {
  if (rc == 0) {
    authenticationRejected = false;
    connectStatus = true;
    SPDLOG_INFO("mqtt connected:{0}:{1} registed:{2}", hosts[hostIndex], port,
                regOK.load());
    if (!regOK) {
      subscribe(&midReg, topicReg.c_str(), 1);
    } else {
      subscribe(&midSetMetric, (topicSetMetric + "#").c_str(), 0);
      int ts;
      subscribe(&ts, (topicGetTele + "#").c_str(), 0);
      sendAllTele = true;
      StartPublisher();
      int tce;
      subscribe(&tce, (topicExecCommand + "#").c_str(), 0);
    }
  } else {
    SPDLOG_ERROR("mqtt can not connect to:{0}:{1} error:{2}", hosts[hostIndex],
                 port, rc);
    authenticationRejected = rc == 4;
    connectStatus = false;
    if (rc == 4) { // usr password wrong
      regOK = false;
      username_pw_set("register", password.c_str());
    }
  }
}
void KEMQTT::on_disconnect(int rc) {
  SPDLOG_ERROR("mqtt disconnected:{0}:{1} error:{2}", hosts[hostIndex], port,
               rc);
  connectStatus = false;
  PersistInFlightMetrics();
  if (registrationDisconnectPending.exchange(false)) {
    registrationReconnectRequested = true;
  }
}
void KEMQTT::on_publish(int mid) {
  std::vector<std::uint64_t> deliveryIds;
  {
    std::lock_guard<std::mutex> lock(mtxPublishAck);
    auto item = publishDeliveries.find(mid);
    if (item == publishDeliveries.end()) {
      return;
    }
    deliveryIds = std::move(item->second);
    publishDeliveries.erase(item);
    publishMetrics.erase(mid);
    for (auto deliveryId : deliveryIds) {
      inFlightDeliveries.erase(deliveryId);
    }
  }
  MetricManager::GetInstance().AckMetrics(northBit, deliveryIds);
  SPDLOG_DEBUG("mqtt PUBACK mid:{} northBit:{} metrics:{}", mid,
               static_cast<int>(northBit), deliveryIds.size());
}

void KEMQTT::on_subscribe(int, int /*qos_count*/, const int * /*granted_qos*/) {
}
void KEMQTT::on_message(const struct mosquitto_message *msg) {
  SPDLOG_INFO("onmessage mid:{0} topic:{1}", msg->mid, msg->topic);

  if (strncmp(msg->topic, topicReg.c_str(), topicReg.size()) == 0) {
    xassets::RegisterResponse reg;
    reg.ParseFromArray(msg->payload, msg->payloadlen);
    token = reg.token();
    username_pw_set(token.c_str(), password.c_str());
    SPDLOG_INFO("token : {0}", token);
    regOK = true;

    registrationDisconnectPending = true;
    const int disconnectRc = disconnect();
    if (disconnectRc != MOSQ_ERR_SUCCESS &&
        disconnectRc != MOSQ_ERR_NO_CONN) {
      registrationDisconnectPending = false;
      registrationReconnectRequested = true;
      connectStatus = false;
      SPDLOG_ERROR("mqtt registration disconnect failed host:{}:{} rc:{}",
                   hosts[hostIndex], port, disconnectRc);
    } else if (disconnectRc == MOSQ_ERR_NO_CONN) {
      registrationDisconnectPending = false;
      registrationReconnectRequested = true;
      connectStatus = false;
    }
  } else if (strncmp(msg->topic, topicSetMetric.c_str(),
                     topicSetMetric.size()) == 0) {
    xassets::Valpkg vp;
    vp.ParseFromArray(msg->payload, msg->payloadlen);
    auto rid = vp.resource_id();
    auto sv = vp.value();
    auto msgID = string(msg->topic + topicSetMetric.size());

    auto &mm = xassets::biz::MetricManager::GetInstance();

    auto rc = mm.SetMetric(rid, sv);
    SPDLOG_INFO("onmessage rid:{0} value:{1} msgid:{2} rc:{3}", rid, sv, msgID, rc);

    // this case for v3r5
    if (-99 == rc) {
      auto &cfgCcbModel = ConfigMetricId::GetInstance();
      auto div = rid.find_last_of('_');
      if (string::npos != div) {
        auto pid = rid.substr(0, div);
        auto v3r5id = rid.substr(div + 1);
        auto stdid = cfgCcbModel.GetReverse(v3r5id);
        auto tid = pid + "_" + stdid;
        rc = mm.SetMetric(tid, sv);
        SPDLOG_INFO("v3r5 pid:{0} v3rid:{1} stdid:{2} tid:{3} rc:{4}", pid,
                    v3r5id, stdid, tid, rc);
      }
    }
    char payload[] = {rc};
    if (rc == 0) {
      publish(NULL, (topSetMetricResp + msgID + "/OK").c_str(), 1, payload, 0);
    } else {
      publish(NULL, (topSetMetricResp + msgID + "/FAIL").c_str(), 1, payload,
              0);
    }
  } else if (strncmp(msg->topic, topicGetTele.c_str(), topicGetTele.size()) ==
             0) {
    string topGetResource = msg->topic;
    string req = "request";
    topGetResource = topGetResource.replace(topGetResource.find("request"),
                                            req.size(), "response");
    topGetResource += "/OK";
    publish(NULL, topGetResource.c_str(), 0, NULL, 0);
    SPDLOG_INFO("onmessage topic:{0}", topGetResource);
    isFirstSendAllTele = true;
    sendAllTele = true;
  } else if (strncmp(msg->topic, topicExecCommand.c_str(),
                     topicExecCommand.size()) == 0) {
    string topRsp = msg->topic;
    string req = "request";
    topRsp = topRsp.replace(topRsp.find("request"), req.size(), "response");
    string req_rst = "/OK";

    char *sp = static_cast<char *>(msg->payload);
    string req_payload(sp, msg->payloadlen);
    string rsp_info = "";
    json js;

    try {
      js = json::parse(req_payload);
      SPDLOG_TRACE("ExecCommand req payload:{0}", js.dump());
      if (js.is_null()) {
        rsp_info = "req payload is null";
        req_rst = "/FAIL";
      } else {
        auto cmd = js["cmd"].get<string>();
        if (strcmp(cmd.c_str(), "GetTagInfo") == 0) {
          auto esn = js["esn"].get<string>();
          auto uindex = js["uindex"].get<int>();
          auto strip = AssetsManager::GetInstance().GetStrip(esn, true);
          string tagInfo;
          auto rt = strip->ReadTagInfo(uindex, tagInfo);
          {
            if (0 != rt) {
              js["info"] =
                  "tag info get failed, return value is " + std::to_string(rt);
              req_rst = "/FAIL";
            } else {
              js["info"] = tagInfo;
            }
          }

        } else {
          js["info"] = "cmd do not supported";
          req_rst = "/FAIL";
        }
      }
    } catch (const exception &e) {
      SPDLOG_ERROR("onmessage topic:{0} payload json parse error:{1}",
                   topicExecCommand, e.what());
    }

    topRsp += req_rst;
    auto rsp_msg = js.dump();
    auto p_char = (char *)(rsp_msg.c_str());
    publish(NULL, (topRsp).c_str(), rsp_msg.length(),
            static_cast<void *>(p_char), 1);
    SPDLOG_TRACE("onmessage send topic:{0}  len:{1}  msg:{2}", topRsp,
                 rsp_msg.length(), rsp_msg);
  }
} // namespace north

void KEMQTT::WriteResourceToFile(char *buf, int len) {
  if (access("/xbrother/data/mqttCache/", F_OK) != 0) {
    system("mkdir -p /xbrother/data/mqttCache/");
  }

  int flags = O_LARGEFILE | O_NOATIME | O_RDWR;
  mode_t modes = 0;
  string filePath =
      "/xbrother/data/mqttCache/" + hosts[hostIndex] + ":" + to_string(port);
  if (access(filePath.c_str(), F_OK) != 0) {
    flags |= O_CREAT;
    modes = S_IRUSR | S_IWUSR;
  } else {
    flags |= O_APPEND;
  }

  int tmpHandle = open(filePath.c_str(), flags, modes);
  if (tmpHandle < 0) {
    SPDLOG_INFO("Open file:{0} error", filePath.c_str());
    return;
  }

  size_t needWrite = len + sizeof(int);
  char *tempBuff = new char[needWrite + 1];
  memset(tempBuff, 0, needWrite + 1);
  memcpy(tempBuff, &len, sizeof(int));
  memcpy(tempBuff + sizeof(int), buf, len);
  int ret = write(tmpHandle, tempBuff, needWrite);
  if (ret != needWrite) {
    SPDLOG_ERROR("Write data error, ret:{0} != len:{1}", ret, len);
  }
  delete tempBuff;

  struct stat statbuf;
  if (tmpHandle >= 0 && fstat(tmpHandle, &statbuf) >= 0) {
    SPDLOG_INFO("File write data success, size{0}", statbuf.st_size);
  }
  close(tmpHandle);
}

void KEMQTT::ReadResourceSendNorth() {
  string filePath =
      "/xbrother/data/mqttCache/" + hosts[hostIndex] + ":" + to_string(port);
  if (access(filePath.c_str(), F_OK) != 0) {
    return;
  }

  int flags = O_LARGEFILE | O_NOATIME | O_RDONLY;
  mode_t modes = 0;

  int tmpHandle = open(filePath.c_str(), flags, modes);
  if (tmpHandle < 0) {
    SPDLOG_ERROR("Open file:{0} error", filePath.c_str());
    unlink(filePath.c_str());
    return;
  }

  int fileSize = 0;
  struct stat statbuf;
  if (fstat(tmpHandle, &statbuf) >= 0) {
    fileSize = statbuf.st_size;
  }
  if (fileSize < sizeof(int) || fileSize > 2 * 1024 * 1024) {
    SPDLOG_ERROR("File size:{0} error", fileSize);
    close(tmpHandle);
    unlink(filePath.c_str());
    return;
  }

  char *pFileBase = new char[fileSize];
  ssize_t ret = read(tmpHandle, pFileBase, fileSize);
  if (ret == fileSize) {
    int file_offset = 0;
    while (file_offset < fileSize) {
      int dataLen = 0;
      memcpy(&dataLen, pFileBase + file_offset, sizeof(int));
      file_offset += sizeof(int);
      publish(NULL, topicResource.c_str(), dataLen, pFileBase + file_offset, 1);
      file_offset += dataLen;
      this_thread::sleep_for(100ms);
    }
  } else {
    SPDLOG_ERROR("File read data error");
  }
  delete pFileBase;

  close(tmpHandle);
  unlink(filePath.c_str());
  SPDLOG_INFO("File read data success, size{0}", fileSize);
}

} // namespace north
} // namespace xassets
