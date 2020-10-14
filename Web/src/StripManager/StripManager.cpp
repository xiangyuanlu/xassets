
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Web/StripManager/StripManager.h>

#include <cinatra/nlohmann_json.hpp>

using namespace cinatra;
using namespace xassets::biz;
using json = nlohmann::json;

void handleStrip(request& req, response& res) {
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
    js["data"]["total"] = strips.size();
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  } else if (method == method_name(POST)) {
    auto js = json::parse(req.body());

    auto com1 = js["primary_port"].get<std::string>();
    auto com2 = js["standby_port"].get<std::string>();
    auto addrStart = std::atoi(js["addr_start"].get<string>().c_str());
    auto addrEnd = std::atoi(js["addr_end"].get<string>().c_str());
    auto name = js["name_prefix"].get<std::string>();
    auto& assetsMng = AssetsManager::GetInstance();

    for (auto addr = addrStart; addr <= addrEnd; addr++) {
      assetsMng.AddStrip(com1, com2, addr,
                         name + std::to_string(addr - addrStart + 1), "");
    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);

  } else if (method == method_name(DEL)) {
  }
}

void InitStripManager(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/api/v1/manage/strip", handleStrip);
}