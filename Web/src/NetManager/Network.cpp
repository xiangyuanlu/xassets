#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Web/NetManager/Network.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>
#include <XAssets/North/NorthManager.h>

using namespace nlohmann;
using namespace xassets::util;

void getNetwork(request &req, response &res) {
  json rJs;
  json data;
  auto GetNetConfig = [&](const string &name) {
    json ethJs;
    ethJs["name"] = name;
    // Network::CheckFile(name.c_str());
    auto network = Network::GetNetWorkByName(name.c_str());

    ethJs["ip"] = std::get<0>(network);
    ethJs["mask"] = std::get<1>(network);
    ethJs["gateway"] = std::get<2>(network);
    ethJs["mac"] = std::get<3>(network);
    data.push_back(ethJs);
  };

  GetNetConfig("bond0");
  GetNetConfig("eth0");
  GetNetConfig("eth1");
  rJs["status"] = Network::GetBondStatus();
  rJs["data"] = data;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void setNetwork(request &req, response &res) {
  json rJs;
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = nlohmann::json::parse(bodyStr.c_str());
  try {
    string sInterfaceId = body["name"];
    string address = body["ip"];
    string netmask = body["mask"];
    string gateway = body["gateway"];
    int status = body["status"];
    if (sInterfaceId == "" || address == "" || netmask == "") {
      rJs["error_code"] = "-1";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    if (Network::SetNetwork(sInterfaceId, address, netmask, gateway, status)) {
      xassets::north::NorthManager::GetInstance().RefreshNorth(true);
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
  } catch (const std::exception &e) {
  }

  rJs["error_code"] = "99";
  rJs["error_msg"] = "Failed";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleNetwork(request &req, response &res) {
  if (0 == access("/dev/i2c-5", F_OK)){
    json rJs;
    if (req.get_method() == "GET") {
      rJs["status"] = 0;
      rJs["data"] = json::array();;
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
    } else {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
    }
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    return;
  }

#ifdef RAINBOW_C
  if (req.get_method() == "GET") {
    json rJs;
    json data = json::array();

    rJs["status"] = 0;
    rJs["data"] = data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
  } else {
    json rJs;
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
  }
#else
  if (req.get_method() == "GET") {
    getNetwork(req, res);
  } else {
    setNetwork(req, res);
  }
#endif
}

void InitHttpNetwork(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, PUT, POST>("/api/v1/network/lan", handleNetwork,
                                           check_m{}, log_m{});
}
