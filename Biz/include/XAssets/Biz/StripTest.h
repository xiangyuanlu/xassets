
#pragma once

#include <iostream>

using namespace std;

namespace xassets {
namespace biz {

class StripTest {
 private:
  int address;

 public:
  int ReadULen();
  int SetULen(int ulen);

  int ReadInsMode();
  int SetInsMode(int insMod);
  string ReadESN();
  string ReadUTag(int uAddr);
};
}  // namespace biz
}  // namespace xassets
