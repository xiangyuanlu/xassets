
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Config/ConfigGpio.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Web/StripManager/StripManager.h>
#include <XAssets/Config/Config.h>

#include <cinatra/nlohmann_json.hpp>
#include <spdlog/spdlog.h>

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

    json jsData;

    if (0 == access("/dev/i2c-5", F_OK)){
      jsData = json::array();
      js["data"] = jsData;
      res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
      return;
    }

    ConfigGpio& cfgGpio = ConfigGpio::GetInstance();
    int power1 = cfgGpio.IN("PWR-DET1") == 0 ? 1 : 0;
    int power2 = cfgGpio.IN("PWR-DET2") == 0 ? 1 : 0;

    static int init_power1 = 0;
    static int init_power2 = 0;

    if (init_power1 == 0) {
      init_power1 = power1;
    }
    if (init_power2 == 0) {
      init_power2 = power2;
    }
#ifdef RAINBOW_C
    jsData["power_status"] = 0;

#else
    jsData["power_status"] = 0;

    if (init_power1 == 1 && power1 == 0) {
      jsData["power_status"] = 1;
    }
    if (init_power2 == 1 && power2 == 0) {
      jsData["power_status"] = 2;
    }

    jsData["power1"] = power1;
    jsData["power2"] = power2;
    jsData["do1"] = cfgGpio.IN("DO1");
    jsData["do2"] = cfgGpio.IN("DO2");
    jsData["lan1"] = atoi(Exec::Run("cat /sys/class/net/eth0/carrier").c_str());

    jsData["lan2"] = atoi(Exec::Run("cat /sys/class/net/eth1/carrier").c_str());

#endif

    std::stringstream ss;
    time_t tmNow = std::time(nullptr);
    ss << std::put_time(std::localtime(&tmNow), "%H:%M:%S");
    jsData["time"] = ss.str();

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

void handleStripAbnormal(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    //get req param
    string esn = "";
    string name = "";
    string dev = "";
    uint8_t dev_type = 0;
    string ab_str="";
    uint8_t ab_type = 0;
    long t_b = 0;
    long t_e = 0;

    auto esn_a = req.get_query_value("esn");
    if ("" != esn_a){
      esn = string(esn_a);
    }
    auto name_a = req.get_query_value("name");
    if ("" != name_a){
      name = string(name_a);
    }
    auto ab_a = req.get_query_value("type");
    if ("" != ab_a){
      ab_str = string(ab_a);
    }
    auto dev_a = req.get_query_value("dev");
    if ("" != dev_a){
      dev = string(dev_a);
    }
    if(!dev.empty()){
      if (0!= dev.compare("strip") && 0!= dev.compare("u")) {
        js["error_code"] = "99";
        js["error_msg"] = "Device type illegal";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
      }
      dev_type = (0 == dev.compare("u"))? AbnormalDevType::Tag:AbnormalDevType::Strip;
    }

    if(! ab_str.empty()){
      auto ab_i = std::atoi(ab_str.c_str());
      if (ab_i > -1 && ab_i < AbnormalType::MaxType){
        ab_type = AbnormalType(ab_i);
      }else{
        js["error_code"] = "99";
        js["error_msg"] = "abnormal type illegal";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;     
      }
    }
    if (!req.get_query_value("time_start").empty()) {
        t_b = (long)(req.get_query_value<uint64_t>("time_start"));
    }
    if (!req.get_query_value("time_end").empty()) {
        t_e = (long)(req.get_query_value<uint64_t>("time_end"));
    }

    if (t_e < t_b) {
        js["error_code"] = "99";
        js["error_msg"] = "Time param error";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }

      auto url = string(req.get_url());
      if (url.find("abnormal_dev.csv") != string::npos) {
        string file_export = Config::CurrentDirExec() + "/www/download/";
        if (access(file_export.c_str(), F_OK) != 0) {
            system(("mkdir -p " + file_export).c_str());
            // mkdir(file_export.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
        }
        file_export += "abnormal_dev.csv";
        if (access(file_export.c_str(), F_OK) == 0) {
            remove(file_export.c_str());
        }
        AssetsManager::GetInstance().GetAbnornalDevs(esn, name, (AbnormalDevType)dev_type, (AbnormalType)ab_type, t_b, t_e, file_export);
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
      }else{
        auto js_devs = AssetsManager::GetInstance().GetAbnornalDevs(esn,name, (AbnormalDevType)dev_type, (AbnormalType)ab_type, t_b, t_e);
        js["data"]["list"] = js_devs;
        js["data"]["totoal"] = js_devs.size();
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
      }
  }
}

void InitRealtime(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET>("/api/v1/realtime/dev_status", handleDevStatus);
  server->set_http_handler<GET>("/api/v1/realtime/strip/summary",
                                handleStripSummary);
  server->set_http_handler<GET>("/api/v1/realtime/strip/detail",
                                handleStripDetial);
  server->set_http_handler<GET>("/api/v1/realtime/u/detail", handleStripUinfo);
  server->set_http_handler<GET>("/api/v1/realtime/strip/abnormal", handleStripAbnormal);
}