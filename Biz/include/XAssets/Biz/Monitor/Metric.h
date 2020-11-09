#pragma once

#include <string>
using namespace std;
namespace xassets {
namespace biz {

class Metric {
  friend class Telemetry;

 private:
  string id;
  string valueTxt;
  int valueInt;
  int type;
  int state = 1;
  uint time;

 public:
  Metric(string val);

 public:
  string ID();
  float ValueFloat();
  string ValueTxt();
  int State();
  uint Time();
};
}  // namespace biz
}  // namespace xassets