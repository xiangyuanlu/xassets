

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
  pthread_t tHandle;
  shared_ptr<MetricQueue> mq;

 private:
  void Publish();

 protected:
  void on_connect(int rc) override;
  void on_disconnect(int rc) override;
  void on_publish(int mid) override;

 public:
  KEMQTT(string host, int port);
  ~KEMQTT();
};

}  // namespace north
}  // namespace xassets