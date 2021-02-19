#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETagLedManager.h>
#include <XAssets/Web/Tencent/Tencent.h>
#include <XAssets/Web/UserLog.h>

#include <chrono>
#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace std::chrono;
// using namespace nlohmann;
using jsonF = nlohmann::basic_json<std::map, std::vector, std::string, bool,
                                   std::int64_t, std::uint64_t, float>;
using namespace xassets::biz;

milliseconds lastGetUSts = 0ms;
milliseconds lastGetTh = 0ms;

int checkAPIKey(request &req, response &res) {
  string apikey = string(req.get_query_value("apikey"));
  if (!xassets::config::ConfigNorth::GetInstance().HttpAuth(apikey)) {
    jsonF jsResp;

    jsResp["err_code"] = -1;
    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
    return -1;
  }
  return 0;
}
void handleU(request &req, response &res) {
  if (checkAPIKey(req, res) != 0) {
    return;
  }
  jsonF jsResp;

  jsResp["err_code"] = 0;

  if (req.get_method() == method_name(GET)) {
    auto action = req.get_query_value("action");
    if (action == "get_status") {
      milliseconds now =
          duration_cast<milliseconds>(system_clock::now().time_since_epoch());
      milliseconds limit =
          xassets::config::ConfigNorth::GetInstance().HttpLimit() * 1ms;
      if (now - lastGetUSts < limit) {
        if (now - lastGetUSts > 10ms) {
          std::this_thread::sleep_for(now - lastGetUSts + 100ms);
        }
      }
      lastGetUSts =
          duration_cast<milliseconds>(system_clock::now().time_since_epoch());
      auto js = AssetsManager::GetInstance().ToTxJson();
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);

    } else {
      int index = -1;
      if (action == "get_th") {
        index = 0;
      } else if (action == "get_th_ex") {
        index = 1;
      }
      if (index < 0) {
        res.set_status_and_content(status_type::bad_request, "bad request",
                                   req_content_type::string);
        return;
      }
      milliseconds now =
          duration_cast<milliseconds>(system_clock::now().time_since_epoch());
      milliseconds limit =
          xassets::config::ConfigNorth::GetInstance().HttpLimit() * 1ms;
      if (now - lastGetTh < limit) {
        if (now - lastGetTh > 10ms) {
          std::this_thread::sleep_for(now - lastGetTh + 100ms);
        }
      }
      lastGetTh =
          duration_cast<milliseconds>(system_clock::now().time_since_epoch());
      jsonF jsList;
      int err = 0;
      bool bErr = false;
      auto strips = AssetsManager::GetInstance().GetStrips(0, "");
      for (auto s : strips) {
        jsList.push_back(s->JsonTh(index, err));
        if (err == 0) {
          bErr = true;
        }
      }
      if (!bErr) {
        jsResp["err_code"] = err;
      }
      jsResp["data"] = jsList;
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
    }
  } else if (req.get_method() == method_name(POST)) {
    auto action = req.get_query_value("action");
    if (action == "set_status") {
      ETagLedManager::GetInstance().Reset();
      ETagLedManager::GetInstance().SetEtagLed(string(req.body()));
      for (int i = 0; i < 100; i++) {
        std::this_thread::sleep_for(50ms);
        if (ETagLedManager::GetInstance().Done()) break;
      }

      auto resJ = ETagLedManager::GetInstance().Result();
      res.set_status_and_content(status_type::ok, resJ.dump(),
                                 req_content_type::json);
      ETagLedManager::GetInstance().Reset();

    } else {
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
    }
  }
}
void InitTencentSDK(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/u", handleU, check_tx{}, log_m{});
}