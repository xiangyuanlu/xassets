
#pragma once

#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Util/SerialPort.h>

#include <map>
#include <memory>
#include <mutex>
#include <tuple>

using namespace xassets::util;
using namespace xassets::config;
using namespace std;
namespace xassets {

namespace biz {
namespace transfer {

class PortManager {
 public:
  static PortManager& GetInstance();

  tuple<shared_ptr<SerialPort>, int> GetPort(string name);

 private:
  PortManager();
  ~PortManager();
  PortManager(const PortManager&) = delete;
  PortManager& operator=(const PortManager&) = delete;

 private:
  std::mutex mtxPort;
  map<string, shared_ptr<SerialPort>> ports;
};
}  // namespace transfer
}  // namespace biz
}  // namespace xassets