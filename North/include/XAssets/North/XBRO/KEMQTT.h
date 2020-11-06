

#pragma once
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <mosquittopp.h>

#include <iostream>
#include <string>
#include <thread>
using namespace std;
using namespace xassets::biz;
namespace xassets {
namespace north {

class KEMQTT : public mosqpp::mosquittopp {
 private:
  /* data */
  string host;
  int port;
  string name;
  string SN;
  pthread_t tHandle;
  shared_ptr<MetricQueue> mq;

 private:
  void MetricPublish();

 protected:
  void on_connect(int rc) override;
  void on_disconnect(int rc) override;
  void on_publish(int mid) override;

 public:
  KEMQTT(string cid, string host, int port, string name);
  ~KEMQTT();
};

}  // namespace north
}  // namespace xassets