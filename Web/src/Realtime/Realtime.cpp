
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Web/StripManager/StripManager.h>

#include <cinatra/nlohmann_json.hpp>

using namespace cinatra;
using namespace xassets::biz;
using namespace xassets::config;
using namespace xassets::util;

using json = nlohmann::json;

void handleDevStatus(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    // json jsData;
    // ConfigGpio& cfgGpio = ConfigGpio::GetInstance();
    // int power1 = cfgGpio.IN("PWR-DET1") == 0 ? 1 : 0;
    // int power2 = cfgGpio.IN("PWR-DET2") == 0 ? 1 : 0;

    // static int init_power1 = 0;
    // static int init_power2 = 0;

    // if (init_power1 == 0) {
    //     init_power1 =  power1;
    // }
    // if (init_power2 == 0) {
    //     init_power2 =  power2;
    // }

    // jsData["power_status"] = 0;

    // if (init_power1 == 1 && power1 == 0) {
    //   jsData["power_status"] = 1;
    // }
    // if (init_power2 == 1 && power2 == 0) {
    //   jsData["power_status"] = 2;
    // }

    // jsData["power1"] = power1;
    // jsData["power2"] = power2;
    // jsData["do1"] = cfgGpio.IN("DO1");
    // jsData["do2"] = cfgGpio.IN("DO2");
    // jsData["lan1"] = atoi(Exec::Run("cat
    // /sys/class/net/eth0/carrier").c_str()); jsData["lan2"] =
    // atoi(Exec::Run("cat /sys/class/net/eth1/carrier").c_str());

    // std::stringstream ss;
    // time_t tmNow = std::time(nullptr);
    // ss << std::put_time(std::localtime(&tmNow), "%H:%M:%S");
    // jsData["time"] = ss.str();

    // js["data"] = jsData;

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

    auto stsTxt = req.get_query_value("status");
    int sts = 0;
    if (!stsTxt.empty()) {
      sts = std::stoi(string(stsTxt));
    }
    auto idTxt = req.get_query_value("key");
    json jsList;
    auto strips = AssetsManager::GetInstance().GetStrips(sts, string(idTxt));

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

    auto esn = req.get_query_value("id");
    if (esn != "") {
      js["error_code"] = "01";
      js["error_msg"] = "no such strip";
      auto strip = AssetsManager::GetInstance().GetStrip(string(esn));
      if (strip != nullptr) {
        js["error_code"] = "00";
        js["error_msg"] = "Okay";

        js["data"] = strip->JsonDetial();
      }
    } else {
      js["error_code"] = "02";
      js["error_msg"] = "esn == null";
    }

    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void handleStripUinfo(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;

    auto esn = req.get_query_value("id");
    if (esn != "") {
      js["error_code"] = "01";
      js["error_msg"] = "no such strip";
      auto strip = AssetsManager::GetInstance().GetStrip(string(esn));
      if (strip != nullptr) {
        js["error_code"] = "00";
        js["error_msg"] = "Okay";

        json jsList;
        auto etags = strip->GetTags();
        for (auto tag : etags) {
          jsList.push_back(tag->ToJson());
        }
        js["data"]["list"] = jsList;
        js["data"]["total"] = jsList.size();
      }
    } else {
      js["error_code"] = "02";
      js["error_msg"] = "esn == null";
    }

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
  server->set_http_handler<GET>("/api/v1/realtime/u/detail", handleStripUinfo);
}