
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Config/ConfigPort.h>

using namespace xassets::biz::transfer;
using namespace xassets::config;
namespace xassets {

namespace biz {

AssetsManager::AssetsManager() {
  // channel = new PairChannel("/dev/ttyV2", "");

  // channel->Start();

  ConfigPort& cfgPt = ConfigPort::GetInstance();

  auto num = cfgPt.PortNum();
  for (auto i = 0; i < num; i++) {
    string pair = cfgPt.PortPair(i);
    if (pair == "") continue;

    if (mapChannel.count(pair)) continue;
    int pos = pair.find("-");
    if (pos <= 0) continue;

    int master = std::stoi(pair.substr(0, pos));
    int slave = std::stoi(pair.substr(pos + 1));
    string portName = cfgPt.PortName(i);
    if (master == slave) {
      shared_ptr<Channel> channel = make_shared<PairChannel>(portName, "");
      mapChannel[pair] = channel;
    } else {
      string portName1 = cfgPt.PortName(slave - 1);
      shared_ptr<Channel> channel =
          make_shared<PairChannel>(portName, portName1);
      mapChannel[pair] = channel;
    }
  }
}

AssetsManager::~AssetsManager() {}
AssetsManager& AssetsManager::GetInstance() {
  static AssetsManager mng;
  return mng;
}
}  // namespace biz
}  // namespace xassets