
#pragma once

#include <XAssets/Util/SerialPortEvent.h>

#include <cinatra.hpp>

using namespace cinatra;
using namespace xassets::util;
class SerialTest : public SerialPortEvent {
 public:
  void OnSend(const char *buffer, int length) override;
  void OnReceive(const char *buffer, int length) override;
};
void InitHttpCOMTest(std::shared_ptr<cinatra::http_server> server);
