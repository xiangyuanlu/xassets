#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <tuple>

using namespace std;
namespace xassets {
namespace biz {

class Metric {
  friend class Telemetry;

 private:
  string id;
  string valueTxt;
  string valType;
  int state =
      1;  //测点（0-通讯中断，1-正常，2-过高报警，3-不正常值，4-过低报警，5-错误数据，6-确认事件，7-未知，8-cep故障，30-停止采集）
  uint time;
  string IndexId;
  std::uint64_t deliveryId = 0;

 public:
  Metric(string val);
  Metric(int state);

 public:
  string ID();

  // ccb iot need name, offset
  std::tuple<string, string> Description();
  std::string GetFullId();
  std::string GetIndexId();

  string ValueTxt();
  int State();
  uint Time();
  string valueType();
  std::uint64_t DeliveryId() const;
  void SetDeliveryId(std::uint64_t id);
  bool IsPeriodicUnchangedMetric() const;
  bool ShouldDispatchAfter(const Metric& previous) const;
  std::shared_ptr<Metric> Clone(std::uint64_t newDeliveryId = 0) const;
  static std::shared_ptr<Metric> Restore(
      const std::string& fullId, const std::string& value,
      const std::string& valueType, int state, uint time,
      const std::string& indexId, std::uint64_t deliveryId);
};
}  // namespace biz
}  // namespace xassets
