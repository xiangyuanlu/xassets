#include <XAssets/Biz/Transfer/PortManager.h>

namespace xassets {

namespace biz {
namespace transfer {

PortManager::PortManager() {}
PortManager::~PortManager() {}
PortManager& PortManager::GetInstance() {
  static PortManager mng;
  return mng;
}

tuple<shared_ptr<SerialPort>, int> PortManager::GetPort(string name) {
  auto pt = ConfigPort::GetInstance().PortName(name);
  auto id = std::get<0>(pt);
  auto devName = std::get<1>(pt);
  std::unique_lock<mutex> lk(mtxPort);

  shared_ptr<SerialPort> pPort = nullptr;
  if (ports.count(devName) <= 0) {
    pPort = make_shared<SerialPort>(devName);
    ports[devName] = pPort;
  } else {
    pPort = ports[devName];
  }

  return {pPort, id};
}
}  // namespace transfer
}  // namespace biz
}  // namespace xassets
