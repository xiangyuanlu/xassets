#pragma once

#include <string>

using namespace std;
namespace xassets {

namespace util {

class SerialPortEvent {
 public:
  virtual void OnSend(const char *buffer, int length) = 0;
  virtual void OnReceive(const char *buffer, int length) = 0;
};
}  // namespace util
}  // namespace xassets