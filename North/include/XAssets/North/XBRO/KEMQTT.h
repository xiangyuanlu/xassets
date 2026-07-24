

#pragma once
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <mosquittopp.h>

#include <atomic>
#include <iostream>
#include <string>
#include <thread>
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
  // support multi IP in a north
  int hostIndex = 0;  //
  std::vector<std::string> hosts;
  int port;
  string name;
  string SN;
  pthread_t tHandle;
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
  string token;

  char buffer[512 * 1024];

  bool sendAllTele;
  bool isFirstSendAllTele;  // has tele been sent
  string topicExecCommand;

 private:
  void MetricPublish();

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
  KEMQTT(string cid, string host, int port, string name);
  ~KEMQTT();
  std::string GetStatus() const;
};

}  // namespace north
}  // namespace xassets
