
#pragma once

#include <XAssets/Util/SerialPort.h>
#include <XAssets/Util/SerialPortEvent.h>

#include <cinatra.hpp>
#include <memory>
using namespace cinatra;
using namespace xassets::util;

class SerialTest : public SerialPortEvent {
 public:
  SerialTest(std::shared_ptr<SerialPort> port);

 public:
  void OnSend(const char *buffer, int length) override;
  void OnReceive(const char *buffer, int length) override;

  void SetWsConn(std::shared_ptr<cinatra::connection<cinatra::NonSSL>> conn);

  int SendMessage(const string &msg);

  void SetCheckType(int pos, string eChar);
 private:
  std::weak_ptr<cinatra::connection<cinatra::NonSSL>> wsConn;
  std::shared_ptr<SerialPort> serialPort;
  char frame[256];
  int frameLen = 0;
  string frmTxt = "";
  string endChar;
  int startByte;
  int checkType;
  void ShowMessage(int mode, const char *buffer, int length);
};
void InitHttpCOMTest(std::shared_ptr<cinatra::http_server> server);
