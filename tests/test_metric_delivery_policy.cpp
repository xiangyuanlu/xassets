#include <XAssets/Biz/Monitor/Metric.h>

#include <cassert>
#include <memory>

using xassets::biz::Metric;

namespace {

std::shared_ptr<Metric> MakeMetric(const std::string& fullId,
                                   const std::string& value,
                                   const std::string& valueType, int state) {
  return Metric::Restore(fullId, value, valueType, state, 100, "", 0);
}

}  // namespace

int main() {
  auto temperature =
      MakeMetric("0_196_1_1_0;内置温度(上)", "31.25", "float", 1);
  auto sameTemperature =
      MakeMetric("0_196_1_1_0;内置温度(上)", "31.25", "float", 1);
  assert(sameTemperature->ShouldDispatchAfter(*temperature));

  auto humidity =
      MakeMetric("0_196_1_7_0;内置湿度(上)", "40.00", "float", 1);
  auto sameHumidity =
      MakeMetric("0_196_1_7_0;内置湿度(上)", "40.00", "float", 1);
  assert(sameHumidity->ShouldDispatchAfter(*humidity));

  auto model =
      MakeMetric("0_001_1_2_0;设备型号", "FAU-A3000-I0404-Dx", "string", 1);
  auto sameModel =
      MakeMetric("0_001_1_2_0;设备型号", "FAU-A3000-I0404-Dx", "string", 1);
  assert(!sameModel->ShouldDispatchAfter(*model));

  auto bonding = MakeMetric("0_001_2_8_0;IP Bonding状态", "0", "int", 1);
  auto sameBonding =
      MakeMetric("0_001_2_8_0;IP Bonding状态", "0", "int", 1);
  assert(!sameBonding->ShouldDispatchAfter(*bonding));

  auto changedBonding =
      MakeMetric("0_001_2_8_0;IP Bonding状态", "1", "int", 1);
  assert(changedBonding->ShouldDispatchAfter(*bonding));

  auto failedModel =
      MakeMetric("0_001_1_2_0;设备型号", "FAU-A3000-I0404-Dx", "string", 3);
  assert(failedModel->ShouldDispatchAfter(*model));
}
