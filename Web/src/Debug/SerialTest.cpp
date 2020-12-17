
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Util/SerialPort.h>
#include <XAssets/Util/SerialPortEvent.h>
#include <XAssets/Util/CRC16.h>
#include <XAssets/Web/Debug/SerialTest.h>
#include <spdlog/spdlog.h>
#include <XAssets/Web/UserLog.h>

#include <array>
#include <chrono>
#include <cinatra/nlohmann_json.hpp>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>

#include "spdlog/fmt/bin_to_hex.h"

using namespace std;
using namespace xassets::biz::transfer;
using namespace xassets::util;

using json = nlohmann::json;

void SerialTest::SetWsConn(
    std::shared_ptr<cinatra::connection<cinatra::NonSSL>> conn) {
  wsConn = conn;
}

int SerialTest::SendMessage(const string& msg) {
  if (frmTxt != msg) {
    frameLen = 0;
    string hexChar = "";
    for (auto c : msg) {
      if (frameLen >= 254) {
        break;
      }
      if (c == '\n') {
        if (hexChar != "") {
          frame[frameLen++] = std::stoi(hexChar, 0, 16);
        }
        break;
      } else if (c == ' ') {
        if (hexChar != "") {
          frame[frameLen++] = std::stoi(hexChar, 0, 16);
        }
        hexChar = "";
      } else {
        hexChar += c;
      }
    }

    if (checkType && frameLen < 253) {
        auto crc = CRC16::ComputeCRC((const uint8_t *)(frame + startByte), frameLen - startByte);
        frame[frameLen++] = (crc >> 0) & 0xff;
        frame[frameLen++] = (crc >> 8) & 0xff;
        if (endChar.size() == 2) {
            frame[frameLen++] = std::stoi(endChar, 0, 16);
        }
        std::stringstream ss;
        ss << std::setfill('0') << std::hex;
        for (int i = 0; i < frameLen; i++) {
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)frame[i]) << " ";
        }
        frmTxt = ss.str();
    } else {
        frmTxt = msg;
    }
  }

  if ((frameLen > 0) && (serialPort != nullptr)) {
    if (spdlog::default_logger()->level() <= spdlog::level::trace) {
      std::array<char, 256> hex;
      std::memcpy(hex.data(), frame, frameLen);
      SPDLOG_TRACE("COM1 {0:n}",
                   spdlog::to_hex(std::begin(hex), std::begin(hex) + frameLen));
    }

    serialPort->Write(frame, frameLen);
  }

  return 0;
}

void SerialTest::ShowMessage(int mode, const char* buffer, int length) {
  if (auto conn = wsConn.lock()) {
    auto now = std::chrono::system_clock::now();
    auto timeNow = std::chrono::system_clock::to_time_t(now);
    auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                     now.time_since_epoch()) %
                 1000;
    std::stringstream ss;

    ss << std::put_time(std::localtime(&timeNow), "%H:%M:%S") << '.'
       << std::setfill('0') << std::setw(3) << nowMs.count()
       << (mode ? " [T] " : " [R] ") << std::setfill('0') << std::hex;
    for (int i = 0; i < length; i++) {
      ss << std::setw(2) << static_cast<unsigned>((unsigned char)buffer[i])
         << " ";
    }
    ss << "\n";
    conn->send_ws_string(ss.str());
  }
}

void SerialTest::SetCheckType(int pos, string eChar) {
    checkType = 1;
    startByte = pos;
    endChar = eChar;
}

SerialTest::SerialTest(std::shared_ptr<SerialPort> port) { serialPort = port; checkType = 0; }
void SerialTest::OnSend(const char* buffer, int length) {
  ShowMessage(1, buffer, length);
}
void SerialTest::OnReceive(const char* buffer, int length) {
  ShowMessage(0, buffer, length);
}

shared_ptr<SerialTest> psPort;

void handleCOMWS(request& req, response& res) {
  assert(req.get_content_type() == content_type::websocket);
  req.on(ws_open, [](request& req) {
    SPDLOG_INFO("websocket connected");
    if (psPort != nullptr) {
      psPort->SetWsConn(req.get_conn<cinatra::NonSSL>());
    }
  });
  req.on(ws_message, [](request& req) {
    auto part_data = req.get_part_data();
    std::string str = std::string(part_data.data(), part_data.length());
    SPDLOG_INFO("websocket ws_message:{0}",str);
    if (psPort != nullptr) {
      psPort->SendMessage(str);
    }
  });
  req.on(ws_error, [](request& req) { SPDLOG_INFO("websocket disconnect"); });
  req.on(ws_close, [](request& req) { SPDLOG_INFO("websocket ws_close"); });
}

void handleSerial(request& req, response& res) {
  auto method = req.get_method();

  json js;

  if (method == method_name(GET)) {
  } else if (method == method_name(POST)) {
    json jsReq = json::parse(req.body());
    auto action = jsReq["action"].get<string>();
    if (action == "start") {
      auto portNum = jsReq["port"].get<int>();
      auto baudrate = jsReq["baud"].get<int>();
      auto checkType = jsReq["check_type"].get<int>();

      auto comP =
          PortManager::GetInstance().GetPort("COM" + std::to_string(portNum));
      auto sp = std::get<0>(comP);
      if (sp.use_count() == 1) {
        sp->SetBaudRate(baudrate);
      }
      psPort = make_shared<SerialTest>(sp);
      sp->SetPortEvent(dynamic_pointer_cast<SerialPortEvent>(psPort));
      if (checkType) {
          auto startByte = jsReq["start_byte"].get<int>();
          auto endChar = jsReq["end_char"].get<string>();
          psPort->SetCheckType(startByte, endChar);
      }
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
  server->set_http_handler<GET, POST>("/api/v1/test/serial", handleSerial, check_m{}, log_m{});
}