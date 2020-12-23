#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Web/Tencent/Tencent.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace xassets::biz;

void handleU(request &req, response &res) {
  json jsResp;

  jsResp["err_code"] = 0;

  if (req.get_method() == method_name(GET)) {
    auto action = req.get_query_value("action");
    if (action == "get_status") {
      auto js = AssetsManager::GetInstance().ToTxJson();
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
    } else {
      int index = 0;
      if (action == "get_th_ex") index = 1;
      json jsList;
      auto strips = AssetsManager::GetInstance().GetStrips(0, "");
      for (auto s : strips) {
        jsList.push_back(s->JsonTh(index));
      }
      jsResp["data"] = jsList;
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
    }
  } else if (req.get_method() == method_name(POST)) {
    auto action = req.get_query_value("action");
    if (action == "set_status") {
    }
    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
  }
}
void InitTencentSDK(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/u", handleU, check_tx{}, log_m{});
}