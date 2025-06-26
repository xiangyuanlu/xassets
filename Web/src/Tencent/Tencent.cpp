#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/ETagLedManager.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Web/Tencent/Tencent.h>
#include <XAssets/Web/UserLog.h>

#include <chrono>
#include <cinatra/nlohmann_json.hpp>
#include <thread>
#include <XAssets/Config/ConfigNorth.h>

using namespace std::chrono;
// using namespace nlohmann;
using jsonF = nlohmann::basic_json<std::map, std::vector, std::string, bool,
                                   std::int64_t, std::uint64_t, float>;
using namespace xassets::biz;

milliseconds lastGetUSts = 0ms;
milliseconds lastGetTh = 0ms;

int checkAPIKey(request &req, response &res) {
  string apikey = string(req.get_query_value("apikey"));
  if (apikey == "a4b5a58b5f5bfaf8cfac63ee05040b49") {
    return 1;  // md5(Xbrother) user+passed=Xbrother
  }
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
  auto authKey = checkAPIKey(req, res);
  if (authKey < 0) {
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
  //tx do not use interface, tx_interface used for gonghang CBC, led need 8 status, so ledset use same to gj
      // auto js = AssetsManager::GetInstance().ToTxJson();
      auto js = AssetsManager::GetInstance().ToGjJson();
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);

    } else {
      int index = -1;
      if (action == "get_th") {
        index = 0;
      } else if (action == "get_th_ex") {
        index = 1;
      } else if (action == "get_t_bak") {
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
      jsonF jsList = jsonF::array();
      int errRet = 0;
      int err = 0;
      bool bErr = false;
      auto strips = AssetsManager::GetInstance().GetStrips(0, "");
      for (auto s : strips) {
        if (authKey == 0) {
          jsList.push_back(s->JsonThTX(index, err));
        } else {
          jsList.push_back(s->JsonThGJ(index, err));
        }

        if (err != 0) {
          bErr = true;
          errRet = err;
        }
      }

      jsonF js;
      if (bErr) {
        js["err_code"] = errRet;
      } else {
        js["err_code"] = 0;
      }
      js["data"] = jsList;
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);

      return;
    }
  } else if (req.get_method() == method_name(POST)) {

    auto north_protcol = xassets::config::ConfigNorth::GetInstance().GetLastSetPro();
    if(1 == north_protcol || 4 ==  north_protcol){
      jsonF js;
      js["err_code"] = -6;
      js["err_message"] = "not support set_status, only http north support set";
      res.set_status_and_content(status_type::ok, js.dump(),req_content_type::json);
      return;
    }

    auto action = req.get_query_value("action");
    if (action == "set_status") {
      ETagLedManager::GetInstance().Reset();
      auto ledSetting = std::string(req.body());

      // ETagLedManager::GetInstance().SetEtagLed(ledSetting,(authKey == 0) ? false : true);
  //tx do not use interface, tx_interface used for gonghang CBC, led need 8 status, so ledset use same to gj
      ETagLedManager::GetInstance().SetEtagLed(ledSetting, true);

      for (int i = 0; i < 100; i++) {
        std::this_thread::sleep_for(50ms);
        if (ETagLedManager::GetInstance().Done()) break;
      }

      auto resJ = ETagLedManager::GetInstance().Result();
      res.set_status_and_content(status_type::ok, resJ.dump(),
                                 req_content_type::json);
      ETagLedManager::GetInstance().Reset();

    } else {
      res.set_status_and_content(status_type::bad_request, jsResp.dump(),
                                 req_content_type::json);
    }
  }
}

void handleGJU(request &req, response &res) {
  auto authKey = checkAPIKey(req, res);
  if (authKey < 0) {
    return;
  }
  jsonF jsResp;

  jsResp["err_code"] = 0;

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
    auto js = AssetsManager::GetInstance().ToGjJson();
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);

  } else if (action == "get_gpio") {
    json js;
    js["err_code"] = 0;
    js["version"] = "V5.3.18";
    json jsData = json::array();

    auto &cfgGpio = xassets::config::ConfigGpio::GetInstance();
    int power1 = cfgGpio.IN("PWR-DET1");
    int power2 = cfgGpio.IN("PWR-DET2");
    json jsD1;
    jsD1["u_id"] = "DI1";
    jsD1["err_code"] = 0;
    jsD1["value"] = (power1 == 0) ? 1 : 0;
    jsD1["status_info"] = (power1 == 0) ? "正常" : "断电";
    jsD1["status_code"] = 0;

    json jsD2;
    jsD2["u_id"] = "DI2";
    jsD2["err_code"] = 0;
    jsD2["value"] = (power2 == 0) ? 1 : 0;

    jsD2["status_info"] = (power2 == 0) ? "正常" : "断电";
    jsD2["status_code"] = 0;

    jsData.push_back(jsD1);
    jsData.push_back(jsD2);

    js["data"] = jsData;
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);

  } else {
    int index = -1;
    if (action == "get_th") {
      index = 0;
    } else if (action == "get_th_ex") {
      index = 1;
    } else if (action == "get_t_bak") {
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
    jsonF jsList = jsonF::array();
    int err = 0;
    bool bErr = false;
    auto strips = AssetsManager::GetInstance().GetStrips(0, "");
    for (auto s : strips) {
      jsList.push_back(s->JsonThGJ(index, err));
      if (err == 0) {
        bErr = true;
      }
    }
    jsonF js;
    if (!bErr) {
      js["err_code"] = err;
    } else {
      js["err_code"] = 0;
    }
    js["data"] = jsList;
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void InitTencentSDK(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/u", handleU, check_tx{}, log_m{});
  server->set_http_handler<GET>("/gju", handleGJU, check_tx{}, log_m{});
}