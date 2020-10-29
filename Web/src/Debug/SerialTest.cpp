
#include <XAssets/Web/Debug/SerialTest.h>

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;

void handleCOMWS(request& req, response& res) {
  assert(req.get_content_type() == content_type::websocket);
  req.on(ws_open,
         [](request& req) { std::cout << "websocket start" << std::endl; });
  req.on(ws_message, [](request& req) {
    auto part_data = req.get_part_data();
    // echo
    std::string str = std::string(part_data.data(), part_data.length());
    req.get_conn<cinatra::NonSSL>()->send_ws_string(str);
    std::cout << str << std::endl;
  });
  req.on(ws_error, [](request& req) {
    std::cout << "websocket pack error or network error" << std::endl;
  });
}

void handleSerial(request& req, response& res) {}

void InitHttpCOMTest(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/api/v1/ws/com", handleCOMWS);
  server->set_http_handler<GET, POST>("api/v1/test/serial", handleSerial);
}