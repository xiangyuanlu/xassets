

#include <XAssets/Config/ConfigUser.h>
#include <XAssets/Web/Auth/Auth.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace xassets::config;

void handleLogin(request& req, response& res) {
  json rJs;
  string account = "";
  string password = "";
  auto host = req.get_header_value("host");
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = json::parse(bodyStr.c_str());
  do {
    try {
      body.at("account").get_to(account);
      body.at("password").get_to(password);
    } catch (const std::exception& e) {
      break;
    }

    ConfigUser& confUser = ConfigUser::GetInstance();
    if (!confUser.UserCheck(account, password)) {
      break;
    }

    auto session = res.start_session();
    session->set_data("userid", string("1"));
    session->set_max_age(3600);
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";

    json data;
    data["account"] = "admin";
    data["name"] = "系统管理员";
    data["session"] = session->get_id();
    rJs["data"] = data;
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  } while (false);
  rJs["error_code"] = "99";
  rJs["error_msg"] = "Failed";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleLogout(request& req, response& res) {
  string sessionStr = "";
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = json::parse(bodyStr.c_str());
  do {
    try {
      body.at("session").get_to(sessionStr);
    } catch (const std::exception& e) {
      break;
    }

    auto ptr = session_manager::get().get_session(sessionStr);
    auto session = ptr.lock();

    if (session == nullptr) {
      break;
    }

    session->remove();
    session_manager::get().check_expire();
  } while (false);

  json rJs;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";

  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleChangePassword(request& req, response& res) {
  json rJs;
  string old_password = "";
  string new_password = "";
  string account = "";
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = json::parse(bodyStr.c_str());
  do {
    try {
      body.at("account").get_to(account);
      body.at("old_password").get_to(old_password);
      body.at("new_password").get_to(new_password);
    } catch (const std::exception& e) {
      break;
    }

    if (new_password.size() < 8 || new_password.size() > 16) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed";

        res.set_status_and_content(status_type::ok, rJs.dump(),
                                   req_content_type::json);
        return;
    }
    ConfigUser& confUser = ConfigUser::GetInstance();
    if (!confUser.UserChangePassword(account, old_password, new_password)) {
      break;
    }

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";

    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  } while (false);
  rJs["error_code"] = "99";
  rJs["error_msg"] = "Failed";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void InitAuth(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<POST>("/api/v1/auth/login", handleLogin);
  server->set_http_handler<POST>("/api/v1/auth/logout", handleLogout);
  server->set_http_handler<POST>("/api/v1/auth/password", handleChangePassword);
}
