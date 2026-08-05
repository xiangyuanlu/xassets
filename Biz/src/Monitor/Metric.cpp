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
std::uint64_t Metric::DeliveryId() const { return deliveryId; }
void Metric::SetDeliveryId(std::uint64_t id) { deliveryId = id; }

bool Metric::IsPeriodicUnchangedMetric() const {
  const auto separator = id.find(';');
  if (separator == std::string::npos || separator + 1 >= id.size()) {
    return false;
  }
  const auto name = id.substr(separator + 1);
  return name.find("温度") != std::string::npos ||
         name.find("湿度") != std::string::npos;
}

bool Metric::ShouldDispatchAfter(const Metric& previous) const {
  return IsPeriodicUnchangedMetric() || id != previous.id ||
         valueTxt != previous.valueTxt || valType != previous.valType ||
         state != previous.state || IndexId != previous.IndexId;
}

std::shared_ptr<Metric> Metric::Clone(std::uint64_t newDeliveryId) const {
  auto copy = std::shared_ptr<Metric>(new Metric(*this));
  copy->deliveryId = newDeliveryId;
  return copy;
}

std::shared_ptr<Metric> Metric::Restore(
    const std::string& fullId, const std::string& value,
    const std::string& valueType, int metricState, uint metricTime,
    const std::string& indexId, std::uint64_t metricDeliveryId) {
  auto metric = std::shared_ptr<Metric>(new Metric(value));
  metric->id = fullId;
  metric->valType = valueType;
  metric->state = metricState;
  metric->time = metricTime;
  metric->IndexId = indexId;
  metric->deliveryId = metricDeliveryId;
  return metric;
}

}  // namespace biz
}  // namespace xassets
