

#include <XAssets/Web/Auth/Auth.h>
#include <XAssets/Web/Auth/AuthManager.h>

#include <cinatra/nlohmann_json.hpp>

void handleLogin(request& req, response& res) {
  if (req.get_method() == "POST") {
    auto ptr = req.get_session();
    auto session = ptr.lock();
    if (session == nullptr) {
      session = res.start_session();
      session->set_max_age(3600);

    } else {
      session->set_need_update(true);
    }

    nlohmann::json jsRes;
    jsRes["error_code"] = "00";
    jsRes["error_msg"] = "Seccessed";

    res.set_status_and_content(status_type::ok, jsRes.dump(),
                               req_content_type::json);
  }

  // nlohmann::json rJs;
  // if (req.get_method() == "POST") {
  //   string session = "";
  //   string account = "";
  //   string password = "";
  //   auto host = req.get_header_value("host");
  //   nlohmann::json body = nlohmann::json::parse(req.body().data());
  //   do {
  //     try {
  //       body.at("account").get_to(account);
  //       body.at("password").get_to(password);
  //     } catch (const std::exception& e) {
  //       break;
  //     }

  //     AuthManager* auth = AuthManager::Instance();
  //     if (!auth->Login(host.data(), account, password, session)) {
  //       break;
  //     }

  //     rJs["error_code"] = "00";
  //     rJs["error_msg"] = "Seccessed";

  //     nlohmann::json data;
  //     data["account"] = "admin";
  //     data["name"] = "系统管理员";
  //     data["session"] = session;
  //     rJs["data"] = data;
  //     res.set_status_and_content(status_type::ok, rJs.dump(),
  //                                req_content_type::json);
  //     return;
  //   } while (false);
  // }
  // rJs["error_code"] = "99";
  // rJs["error_msg"] = "Faild";
  // res.set_status_and_content(status_type::ok, rJs.dump(),
  //                            req_content_type::json);
}

void InitAuth(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/auth/login", handleLogin,
                                           enable_cache{false});
}
