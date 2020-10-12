#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/Auth/Auth.h>
#include <XAssets/Web/Debug/Debug.h>
#include <XAssets/Web/NetManager/NetManager.h>
#include <XAssets/Web/WebAPI.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;
using namespace xassets::config;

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
  server->set_cache_max_age(5);

  InitHttpNetManager(server);
  InitHttpDebug(server);
  InitAuth(server);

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