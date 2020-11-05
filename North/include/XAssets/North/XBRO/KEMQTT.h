

#pragma once
#include <mosquittopp.h>

#include <iostream>
#include <string>
using namespace std;
using namespace mosqpp;
namespace xassets {
namespace north {

class KEMQTT : public mosquittopp {
 private:
  /* data */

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