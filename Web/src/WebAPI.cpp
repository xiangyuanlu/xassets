#include <XAssets/Web/WebAPI.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;

namespace xassets {
namespace web {

WebAPI::WebAPI() {
  server = new http_server(4);

  bool r = server->listen("0.0.0.0", "8080");
  if (!r) {
    return;
  }

  server->enable_http_cache(false);  // set global cache
  server->set_res_cache_max_age(86400);
  server->set_cache_max_age(5);
  server->set_http_handler<GET, POST>(
      "/hello", [](request& req, response& res) {
        json js;
        js["ss"] = "test";
        res.set_status_and_content(status_type::ok, js.dump(),
                                   req_content_type::json);
      });

  std::thread tServer([&] { server->run(); });

  tServer.detach();
}

WebAPI::~WebAPI() {}
WebAPI& WebAPI::GetInstance() {
  static WebAPI api;
  return api;
}

}  // namespace web
}  // namespace xassets