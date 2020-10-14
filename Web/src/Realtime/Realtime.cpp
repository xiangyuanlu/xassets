
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Web/StripManager/StripManager.h>

#include <cinatra/nlohmann_json.hpp>

using namespace cinatra;
using namespace xassets::biz;
using json = nlohmann::json;

void handleDevStatus(request& req, response& res) {}

void InitRealtime(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/api/v1/realtime/dev_status",
                                           handleDevStatus);
}