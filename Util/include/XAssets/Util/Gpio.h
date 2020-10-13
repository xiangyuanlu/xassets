#pragma once

#include <string>

using namespace std;
namespace xassets {

namespace util {

class Gpio {
 public:
  Gpio(const string &name, const string &dir, int port, int value);

  int IN();
  int OUT(int value);
};
}  // namespace util
}  // namespace xassets