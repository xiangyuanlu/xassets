

#include <XAssets/Web/Auth/Auth.h>
#include <XAssets/Web/Auth/AuthManager.h>

#include <cinatra/nlohmann_json.hpp>

void handleLogin(request& req, response& res) {
  nlohmann::json rJs;
  string account = "";
  string password = "";
  auto host = req.get_header_value("host");
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
  do {
    try {
      body.at("account").get_to(account);
      body.at("password").get_to(password);
    } catch (const std::exception& e) {
      break;
    }

    AuthManager* auth = AuthManager::Instance();
    if (!auth->Login(host.data(), account, password)) {
      break;
    }

    auto session = res.start_session();
    session->set_data("userid", string("1"));
    session->set_max_age(3600);
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";

    nlohmann::json data;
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
  cout << "handleLogout 1" << endl;
  string sessionStr = "";
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
  do {
    try {
      body.at("session").get_to(sessionStr);
    } catch (const std::exception& e) {
      cout << "body not find session" << endl;
      break;
    }

    auto ptr = session_manager::get().get_session(sessionStr);
    auto session = ptr.lock();

    if (session == nullptr) {
      cout << "not login1" << endl;
      break;
    }
    cout << "session:" << session->get_id() << endl;
    std::string uuu = session->get_data<std::string>("userid");
    if (uuu != "1") {
      cout << "not login2" << endl;
    } else {
      cout << "is login" << endl;
    }
    session->remove();
    session_manager::get().check_expire();
  } while (false);

  nlohmann::json rJs;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Seccessed";

  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
  cout << "handleLogout end" << endl;
}

void handleChangePassword(request& req, response& res) {
  nlohmann::json rJs;
  string old_password = "";
  string new_password = "";
  string account = "";
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
  do {
    try {
      body.at("account").get_to(account);
      body.at("old_password").get_to(old_password);
      body.at("new_password").get_to(new_password);
    } catch (const std::exception& e) {
      break;
    }

    AuthManager* auth = AuthManager::Instance();
    if (!auth->ChangePassword(account, old_password, new_password)) {
      break;
    }

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";

    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  } while (false);
  rJs["error_code"] = "99";
  rJs["error_msg"] = "Failed";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleNorth(request& req, response& res) {
  AuthManager* auth = AuthManager::Instance();
  nlohmann::json rJs;
  if (req.get_method() == "POST") {
    string password;
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    try {
      body.at("password").get_to(password);
      if (auth->SetNorthAccount(password)) {
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Seccessed";
      }
    } catch (const std::exception& e) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
    }

  } else {
    string account = "";
    string password = "";
    auth->GetNorthAccount(account, password);
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";
    nlohmann::json data;
    data["account"] = account;
    data["password"] = password;
    rJs["data"] = data;
  }
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void InitAuth(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<POST>("/api/v1/auth/login", handleLogin);
  server->set_http_handler<POST>("/api/v1/auth/logout", handleLogout);
  server->set_http_handler<POST>("/api/v1/auth/change_password",
                                 handleChangePassword);
  server->set_http_handler<GET, POST>("/api/v1/auth/north", handleNorth);
}
