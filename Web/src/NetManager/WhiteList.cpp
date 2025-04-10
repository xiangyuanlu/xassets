#include <XAssets/Config/ConfigWhiteList.h>
#include <XAssets/Web/NetManager/WhiteList.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <list>

using namespace nlohmann;
using namespace xassets::config;

void handleWhiteList(request& req, response& res) {
  json rJs;
  if (0 == access("/dev/i2c-5", F_OK)){
    if (req.get_method() == "GET") {
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
    }else {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
    }
    res.set_status_and_content(status_type::ok, rJs.dump(),  req_content_type::json);
  }

#ifdef RAINBOW_C
  if (req.get_method() == "GET") {
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
  } else {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
  }

#else

  ConfigWhiteList& confWhl = ConfigWhiteList::GetInstance();
  if (req.get_method() == "GET") {
    json data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";

    auto whiteList = confWhl.GetWhiteList();
    for (auto ip : whiteList) {
      json js;
      string temp = ip.first;
      if (ip.second.size() > 0) {
        temp += ":" + ip.second;
      }
      js["ip"] = temp;
      data.push_back(js);
    }
    rJs["data"] = data;
  } else {
    bool bRet = false;
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    string start_ip = "";
    string end_ip = "";
    if (req.get_method() == "POST") {
      string old_start_ip = "";
      string old_end_ip = "";
      try {
        body.at("new_start_ip").get_to(start_ip);
        body.at("new_end_ip").get_to(end_ip);
        body.at("old_start_ip").get_to(old_start_ip);
        body.at("old_end_ip").get_to(old_end_ip);
      } catch (const std::exception& e) {
      }
      bRet = confWhl.AddWhiteList(start_ip, end_ip, old_start_ip, old_end_ip);

    } else {
      string ip;
      try {
        body.at("ip").get_to(ip);
      } catch (const std::exception& e) {
      }

      start_ip = ip.substr(0, ip.find(":"));
      end_ip = ip.substr(ip.find(":") + 1);
      bRet = confWhl.DelWhiteList(start_ip, end_ip);
    }
    if (bRet) {
      rJs["error_code"] = "00";
      rJs["error_msg"] = "Okay";
    } else {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
    }
  }
#endif

  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}
void InitHttpWhiteList(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/api/v1/network/whitelist",
                                           handleWhiteList, check_m{}, log_m{});
}
