

#include <XAssets/Web/NetManager/WhiteList.h>

void handleWhiteList(request& req, response& res) {
  res.set_status_and_content(status_type::ok, "hello world");
}

void InitHttpWhiteList(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/network/whitelist",
                                           handleWhiteList);
}
