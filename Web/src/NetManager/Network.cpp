#include <XAssets/Web/NetManager/Network.h>

void handleNetwork(request& req, response& res) {
  res.set_status_and_content(status_type::ok, "hello world");
}

void InitHttpNetwork(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/network", handleNetwork);
}
