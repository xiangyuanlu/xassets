#pragma once

#include <tuple>
#include <vector>
using namespace std;

namespace xassets {
namespace biz {

class Firmware {
 private:
  Firmware();
  ~Firmware();
  Firmware(const Firmware&) = delete;
  Firmware& operator=(const Firmware&) = delete;

 private:
  std::vector<char> buffer;
  char tmpBuffer[256];

 public:
  static Firmware& GetInstance();
  int Reload();

  tuple<char*, int> GetBegin();
  tuple<char*, int> GetData();
  tuple<char*, int> GetFinish();
  tuple<char*, int> GetActive();
};
}  // namespace biz
}  // namespace xassets
