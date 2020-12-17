
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/Debug/Debug.h>
#include <spdlog/spdlog.h>

#include <cinatra/nlohmann_json.hpp>

using namespace xassets::config;

void handleLog(request& req, response& res) {
  if (req.get_method() == "GET") {
    nlohmann::json js;
    ConfigGlobal& cfg = ConfigGlobal::GetInstance();

    js["level"] =
        (int)(spdlog::default_logger_raw()->level());  // cfg.GetLogLevel();

    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
    try {
    } catch (const std::exception& e) {
    }

  } else {
    nlohmann::json js = nlohmann::json::parse(req.body());
    try {
      int level = js["level"].get<int>();
      if (level >= 0 && level <= 6) {
        spdlog::set_level(static_cast<spdlog::level::level_enum>(level));
        spdlog::flush_on(static_cast<spdlog::level::level_enum>(level));
        res.set_status_and_content(status_type::ok, "OK");
        return;
      }

    } catch (const std::exception& e) {
    }
    res.set_status_and_content(status_type::internal_server_error, "Fail");
  }
}

void InitHttpDebug(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/debug/log", handleLog);
}