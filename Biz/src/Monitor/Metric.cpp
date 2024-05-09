#include <XAssets/Biz/Monitor/Metric.h>

#include <ctime>
#include <string>
namespace xassets {
namespace biz {

Metric::Metric(string val) : state(1), valueTxt(val) {
  time = std::time(nullptr);
}
Metric::Metric(int state) : state(state) {
  time = std::time(nullptr);
  valueTxt = "";
}

// string Metric::ID() { return id; }
string Metric::ID() {
  size_t offset = id.find(";");
  return std::string::npos == offset ? id : id.substr(0, offset);
}

std::string Metric::GetIndexId(){
  return IndexId;
}

std::tuple<string, string> Metric::Description() {
  size_t offset = id.find_first_of(";");
  if (std::string::npos == offset || id.length() == offset) {
    return {id, "NO_DESCRIPTION"};
  } else {
    return {id.substr(0, offset), id.substr(offset + 1)};
  }
}

std::string Metric::GetFullId() { return id; }

string Metric::ValueTxt() { return valueTxt; }
int Metric::State() { return state; }
uint Metric::Time() { return time; }
string Metric::valueType() { return valType; }

}  // namespace biz
}  // namespace xassets