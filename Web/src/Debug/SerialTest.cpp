
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Util/SerialPort.h>
#include <XAssets/Util/SerialPortEvent.h>
#include <XAssets/Web/Debug/SerialTest.h>

#include <cinatra/nlohmann_json.hpp>
#include <memory>
#include <sstream>

using namespace std;
using namespace xassets::biz::transfer;
using namespace xassets::util;

using json = nlohmann::json;

void SerialTest::SetWsConn(
    std::shared_ptr<cinatra::connection<cinatra::NonSSL>> conn) {
  wsConn = conn;
}
void SerialTest::OnSend(const char* buffer, int length) {}
void SerialTest::OnReceive(const char* buffer, int length) {
  if (auto conn = wsConn.lock()) {
    std::stringstream ss;
    ss << std::setfill('0') << std::hex;
    for (int i = 0; i < length; i++) {
      ss << std::setw(2) << static_cast<unsigned>((unsigned char)buffer[i])
         << " ";
    }
    ss << "\n";
    conn->send_ws_string(ss.str());
  }
}

shared_ptr<SerialTest> psPort;

void handleCOMWS(request& req, response& res) {
  assert(req.get_content_type() == content_type::websocket);
  req.on(ws_open, [](request& req) {
    std::cout << "websocket start" << std::endl;
    if (psPort != nullptr) {
      psPort->SetWsConn(req.get_conn<cinatra::NonSSL>());
    }
  });
  req.on(ws_message, [](request& req) {
    auto part_data = req.get_part_data();
    // echo
    std::string str = std::string(part_data.data(), part_data.length());
    req.get_conn<cinatra::NonSSL>()->send_ws_string(str);
    // req.get_conn<cinatra::NonSSL>()->
    std::cout << str << std::endl;
  });
  req.on(ws_error, [](request& req) {
    psPort = nullptr;
    std::cout << "websocket pack error or network error" << std::endl;
  });
}

void handleSerial(request& req, response& res) {
  auto method = req.get_method();

  json js;

  if (method == method_name(GET)) {
  } else if (method == method_name(POST)) {
    json jsReq = json::parse(req.body());
    auto action = jsReq["action"].get<string>();
    if (action == "start") {
      psPort = make_shared<SerialTest>();

      auto comP = PortManager::GetInstance().GetPort("COM1");

      std::get<0>(comP)->SetPortEvent(
          dynamic_pointer_cast<SerialPortEvent>(psPort));

    } else if (action == "stop") {
      psPort = nullptr;
    }
  }

  js["error_code"] = "00";
  js["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}

void InitHttpCOMTest(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/api/v1/ws/com", handleCOMWS);
  server->set_http_handler<GET, POST>("/api/v1/test/serial", handleSerial);
}