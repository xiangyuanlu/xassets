#include <XAssets/Web/NetManager/IpBond.h>

void handleIpBondStatus(request& req, response& res) {
  res.set_status_and_content(status_type::ok, "hello world");
}

void handleIpBond(request& req, response& res) {
  res.set_status_and_content(status_type::ok, "hello world");
}

void InitHttpIpBond(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, PUT>("/api/v1/network/ipbonding/status",
                                     handleIpBondStatus);
  server->set_http_handler<GET, PUT>("api/v1/network/ipbonding", handleIpBond);
}
