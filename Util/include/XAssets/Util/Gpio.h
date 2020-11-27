#pragma once

#include <fstream>
#include <memory>
#include <mutex>
#include <string>
using namespace std;
namespace xassets {

namespace util {

class Gpio {
 public:
  Gpio(const string &name, const string &dir, int port);

  int IN();
  int OUT(int value);

 private:
  shared_ptr<fstream> fValue;

  std::mutex mtx;
};
}  // namespace util
}  // namespace xassets