#include <XAssets/Biz/Monitor/Metric.h>

#include <ctime>
namespace xassets {
namespace biz {

Metric::Metric(string val) : state(1), valueTxt(val) {
  time = std::time(nullptr);
}
Metric::Metric(int state) : state(state) { time = std::time(nullptr); valueTxt = ""; }
string Metric::ID() { return id; }

string Metric::ValueTxt() { return valueTxt; }
int Metric::State() { return state; }
uint Metric::Time() { return time; }
}  // namespace biz
}  // namespace xassets