
#pragma once

#include <XAssets/Util/SerialPortEvent.h>

#include <memory>
#include <string>

using namespace std;
namespace xassets {

namespace util {

class SerialPort {
 public:
  SerialPort(const string &name);
  ~SerialPort();
  int Open();
  int Close();
  int SetBaudRate(int baudrate);
  int SetReadTimeout(int timeout);

  int Read(char *buffer, int length);

  int Write(const char *buffer, int length);
  bool poll(int timeout, int mode);
  int SetPortEvent(shared_ptr<SerialPortEvent> event);

 private:
  string portName;
  int fdSp;
  int baudrate;
  int readTimeout;
  long lastSendTime = 0;
  std::weak_ptr<SerialPortEvent> pEvent;

  enum SelectMode { SELECT_READ = 1, SELECT_WRITE = 2, SELECT_ERROR = 4 };
};
}  // namespace util
}  // namespace xassets
