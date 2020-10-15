
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Web/StripManager/StripManager.h>

#include <cinatra/nlohmann_json.hpp>

using namespace cinatra;
using namespace xassets::biz;
using json = nlohmann::json;

void handleDevStatus(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    json jsData;
    jsData["power1"] = 1;
    jsData["power2"] = 1;
    jsData["power_status"] = 0;
    jsData["do1"] = 1;
    jsData["do2"] = 1;
    jsData["lan1"] = 1;
    jsData["lan2"] = 1;

    js["data"] = jsData;
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void handleStripSummary(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    json jsList;
    auto strips = AssetsManager::GetInstance().GetStrips();

    for (auto s : strips) {
      jsList.push_back(s->ToJson());
    }
    js["data"]["list"] = jsList;
    js["data"]["totoal"] = jsList.size();

    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void handleStripDetial(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    json jsBase;
    jsBase["id"] = 1;
    jsBase["name"] = "";
    jsBase["type"] = 1;
    jsBase["primary_port"] = 1;
    jsBase["standby_port"] = 1;
    jsBase["addr"] = "1";
    js["data"]["base_info"] = jsBase;

    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void InitRealtime(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET>("/api/v1/realtime/dev_status", handleDevStatus);
  server->set_http_handler<GET>("/api/v1/realtime/strip/summary",
                                handleStripSummary);
  server->set_http_handler<GET>("/api/v1/realtime/strip/detail",
                                handleStripDetial);
}