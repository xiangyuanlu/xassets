
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/Debug/Debug.h>

#include <cinatra/nlohmann_json.hpp>

using namespace xassets::config;

void handleLog(request& req, response& res) {
  if (req.get_method() == "GET") {
    nlohmann::json js;
    ConfigGlobal& cfg = ConfigGlobal::GetInstance();

    js["level"] = cfg.GetLogLevel();

    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  } else {
    res.set_status_and_content(status_type::ok, "hello world");
  }
}

void InitHttpDebug(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/debug/log", handleLog);
}