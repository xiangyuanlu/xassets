#include <XAssets/Biz/Monitor/Metric.h>

#include <ctime>
namespace xassets {
namespace biz {

Metric::Metric(string val) { time = std::time(nullptr); }
string Metric::ID() { return id; }
float Metric::ValueFloat() { return 0.1f; }
string Metric::ValueTxt() { return valueTxt; }
int Metric::State() { return state; }
uint Metric::Time() { return time; }
}  // namespace biz
}  // namespace xassets