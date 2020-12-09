
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Web/Wireless/Zigbee.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace std;
using namespace xassets::biz;
using namespace xassets::biz::transfer;
void handleAutoSearch(request &req, response &res) {
  json jsResp;

  jsResp["error_code"] = "00";
  jsResp["error_msg"] = "Okay";

  if (req.get_method() == method_name(GET)) {
    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
  } else if (req.get_method() == method_name(POST)) {
    auto channel = AssetsManager::GetInstance().GetPairChannel("COM10", "");
    if (channel != nullptr) {
      auto zc = dynamic_pointer_cast<ZigbeeChannel>(channel);
      if (zc != nullptr) {
        zc->SwitchMode(ZigbeeSearch);
      }
    }
    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
  }
}

void InitHttpZigbee(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/api/v1/wireless/auto_search",
                                      handleAutoSearch);
}
