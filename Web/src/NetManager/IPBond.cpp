#include <XAssets/Web/NetManager/IpBond.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>

using namespace nlohmann;
void handleIpBondStatus(request& req, response& res) {
  json jsResp;
  jsResp["error_code"] = "00";
  jsResp["error_msg"] = "Okay";
  jsResp["switch"] = 0;
  res.set_status_and_content(status_type::ok, jsResp.dump(),
                             req_content_type::json);
}

void handleIpBond(request& req, response& res) {
  res.set_status_and_content(status_type::ok, "hello world");
}

void InitHttpIpBond(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, PUT>("/api/v1/network/ipbonding/status",
                                     handleIpBondStatus);
  server->set_http_handler<GET, PUT>("api/v1/network/ipbonding", handleIpBond);
}
