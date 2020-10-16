#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/Auth/Auth.h>
#include <XAssets/Web/Debug/Debug.h>
#include <XAssets/Web/NetManager/NetManager.h>
#include <XAssets/Web/Realtime/Realtime.h>
#include <XAssets/Web/StripManager/StripManager.h>
#include <XAssets/Web/System/System.h>
#include <XAssets/Web/WebAPI.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;
using namespace xassets::config;
using namespace cinatra;
namespace xassets {
namespace web {

WebAPI::WebAPI() {
  server = std::make_shared<http_server>(4);
  ConfigGlobal& confGbl = ConfigGlobal::GetInstance();
  bool r = server->listen(confGbl.GetWebIP(), confGbl.GetWebPort());
  if (!r) {
    return;
  }

  server->enable_http_cache(false);  // set global cache
  server->set_res_cache_max_age(86400);
  server->set_cache_max_age(86400);

  server->set_download_check([](request& req, response& res) -> bool {
    auto ptr = req.get_session();
    auto session = ptr.lock();
    if (session != nullptr) {
      return true;
    }
    auto url = req.get_url();

    if (url.compare(url.length() - 4, 4, "html") != 0) {
      return true;
    }
    if (url == "/index.html") {
      return true;
    }
    res.redirect("/index.html");
    return true;
  });

  server->set_http_handler<GET>(
      "/api/v1/product", [](request& req, response& res) {
        nlohmann::json jsRes;
        jsRes["type"] = 1;
        jsRes["error_code"] = "00";
        jsRes["error_msg"] = "Seccessed";

        res.set_status_and_content(status_type::ok, jsRes.dump(),
                                   req_content_type::json);
      });
  server->set_http_handler<GET>("/", [](request& req, response& res) {
    auto ptr = req.get_session();
    auto session = ptr.lock();
    if (session == nullptr) {
      res.redirect("/index.html");
      return;
    }
    // session->
    res.redirect("/index.html");
  });

  InitAuth(server);
  InitRealtime(server);
  InitStripManager(server);

  InitHttpNetManager(server);
  InitHttpDebug(server);
  InitHttpSystem(server);

  std::thread trdHttp([&] { server->run(); });

  trdHttp.detach();
}

WebAPI::~WebAPI() {}
WebAPI& WebAPI::GetInstance() {
  static WebAPI api;
  return api;
}

}  // namespace web
}  // namespace xassets