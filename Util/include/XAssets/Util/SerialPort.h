
#pragma once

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

 private:
  string portName;
  int fdSp;
  int baudrate;
  int readTimeout;
};
}  // namespace util
}  // namespace xassets
