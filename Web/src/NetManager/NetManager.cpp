#include <XAssets/Web/NetManager/NetManager.h>

void InitHttpNetManager(std::shared_ptr<cinatra::http_server> server) {
  InitHttpNetwork(server);
  InitHttpWhiteList(server);
  InitHttpIpBond(server);
}