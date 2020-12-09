
#include <XAssets/Web/Wireless/Zigbee.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace std;

void handleAutoSearch(request &req, response &res) {
  //   json rJs;
  //   if (req.get_method() == "GET") {
  //   }

  //   rJs["error_code"] = "00";
  //   rJs["error_msg"] = "Okay";
  //   res.set_status_and_content(status_type::ok, rJs.dump(),
  //                              req_content_type::json);
}

void InitHttpSystem(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/api/v1/wireless/auto_search",
                                      handleAutoSearch);
}
