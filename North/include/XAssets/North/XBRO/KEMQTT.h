

#pragma once
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <mosquittopp.h>

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

using namespace std;
using namespace xassets::biz;
namespace xassets {
namespace north {

class KEMQTT : public mosqpp::mosquittopp {
 private:
  /* data */

  std::atomic<bool> running{true};
  std::thread trdMonitor;
  std::thread trdPublish;
  std::mutex mtxPublisher;
  std::condition_variable cvPublisherStopped;
  bool publisherStopped = true;
  // support multi IP in a north
  int hostIndex = 0;  //
  string hostConfig;
  std::vector<std::string> hosts;
  int port;
  string name;
  std::atomic<int> keepAlive;
  int protocol;
  std::uint8_t northBit;
  string SN;
  shared_ptr<MetricQueue> mq;
  string topicReg;
  int midReg;
  string topicPush;
  string topicResource;
  string topicSetMetric;
  string topicGetTele;
  string topGetTeleResp;
  int midSetMetric;

  string topSetMetricResp;
  string password;
  std::atomic<bool> regOK{false};
  std::atomic<bool> connectStatus{false};
  std::atomic<bool> authenticationRejected{false};
  std::atomic<bool> reconnectRequested{false};
  std::atomic<bool> registrationDisconnectPending{false};
  std::atomic<bool> registrationReconnectRequested{false};
  string token;

  char buffer[512 * 1024];

  std::atomic<bool> sendAllTele{true};
  std::atomic<bool> isFirstSendAllTele{true};  // has tele been sent
  string topicExecCommand;
  std::mutex mtxPublishAck;
  std::map<int, std::vector<std::uint64_t>> publishDeliveries;
  std::map<int, std::vector<shared_ptr<Metric>>> publishMetrics;
  std::unordered_set<std::uint64_t> inFlightDeliveries;

 private:
  void StartPublisher();
  void MetricPublish();
  void PublishMetrics(const std::vector<shared_ptr<Metric>>& metrics,
                      int protocol);
  void ReplayPending(int protocol);
  void PersistInFlightMetrics();

  int StopLoopWithDeadline(const char* reason);
  bool SocketIsStale() const;
  void ReconnectCurrentHost(const char* reason);
  void RestartConnection(bool preserveRegistration = false);
  void Monitor();

 protected:
  void on_connect(int rc) override;
  void on_disconnect(int rc) override;
  void on_publish(int mid) override;
  void on_subscribe(int, int /*qos_count*/,
                    const int* /*granted_qos*/) override;
  void on_message(const struct mosquitto_message* /*message*/) override;

  void WriteResourceToFile(char* buf, int len);
  void ReadResourceSendNorth();

 public:
  KEMQTT(string cid, string host, int port, string name, int keepAlive,
         std::uint8_t northBit, int protocol);
  ~KEMQTT();
  bool SameConnection(const string& host, int port, const string& name,
                      std::uint8_t northBit, int protocol) const;
  std::uint8_t NorthBit() const;
  std::string EndpointKey() const;
  void UpdateKeepAlive(int value);
  void RequestReconnect();
  std::string GetStatus() const;
};

}  // namespace north
}  // namespace xassets
