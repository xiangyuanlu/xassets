
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigZigbee.h>
#include <XAssets/Web/Wireless/Zigbee.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace std;
using namespace xassets::biz;
using namespace xassets::biz::transfer;
using namespace xassets::config;

void handleZigbeeInfo(request &req, response &res) {
  auto &cfgZig = ConfigZigbee::GetInstance();
  json jsResp;
  jsResp["error_code"] = "00";
  jsResp["error_msg"] = "Okay";
  if (req.get_method() == method_name(GET)) {
    auto port = string(req.get_query_value("port"));
    json jsZigbee;

    jsZigbee["net_id"] = cfgZig.GetZigbeePanID(port);
    jsZigbee["local_id"] = cfgZig.GetZigbeeAddr(port);
    jsZigbee["comm_channel"] = cfgZig.GetZigbeeChannel(port);
    jsZigbee["local_dBm"] = cfgZig.GetPowerLevel(port);
    jsZigbee["send_retry"] = cfgZig.GetTryNum(port);
    jsZigbee["retry_time"] = cfgZig.GetTryInterval(port);
    jsZigbee["dev_dBm"] = cfgZig.GetRemotePower(port);
    jsZigbee["heart_cycle"] = cfgZig.GetRemoteHeartbeat(port);
    jsZigbee["heart_retry"] = cfgZig.GetRemoteTryNum(port);
    jsZigbee["collect_cycle"] = cfgZig.GetRemoteCollectCycle(port);
    jsZigbee["temp_limit"] = cfgZig.GetRemoteTempThres(port);
    jsZigbee["humi_limit"] = cfgZig.GetRemoteHumiThres(port);
//    jsZigbee["install_mode"] = cfgZig.GetRemoteInsMod(port);
    jsZigbee["search_time"] = cfgZig.GetRemoteAutoTime(port);
    jsZigbee["framing_time"] = cfgZig.GetFrameInternal(port);
    jsZigbee["framing_len"] = cfgZig.GetFrameLength(port);
    auto &mngZig = ZigbeeManager::GetInstance();
    jsZigbee["module_state"] = mngZig.ModuleState(port);
    // dev_dBm
    // send_retry
    json jsData;
    jsData["mode"] = 0;
    jsData["port"] = port;
    jsData["zigbee"] = jsZigbee;

    jsResp["data"] = jsData;

    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
  } else if (req.get_method() == method_name(POST)) {
    string bodyStr = string(req.body().begin(), req.body().end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    try {
      string port;
      int mode;
      body.at("port").get_to(port);
      body.at("mode").get_to(mode);
      if (mode == 0) {
        json zigbee = body.at("zigbee").get<nlohmann::json>();
        cfgZig.SetZigbeePanID(port, zigbee.at("net_id").get<int>());
        cfgZig.SetZigbeeAddr(port, zigbee.at("local_id").get<int>());
        cfgZig.SetZigbeeChannel(port, zigbee.at("comm_channel").get<int>());
        cfgZig.SetPowerLevel(port, zigbee.at("local_dBm").get<int>());
        cfgZig.SetTryNum(port, zigbee.at("send_retry").get<int>());
        cfgZig.SetTryInterval(port, zigbee.at("retry_time").get<int>());
        cfgZig.SetRemotePower(port, zigbee.at("dev_dBm").get<int>());
        cfgZig.SetRemoteHeartbeat(port, zigbee.at("heart_cycle").get<int>());
        cfgZig.SetRemoteTryNum(port, zigbee.at("heart_retry").get<int>());
        cfgZig.SetRemoteCollectCycle(port,
                                     zigbee.at("collect_cycle").get<int>());
        cfgZig.SetRemoteTempThres(port, zigbee.at("temp_limit").get<int>());
        cfgZig.SetRemoteHumiThres(port, zigbee.at("humi_limit").get<int>());
//        cfgZig.SetRemoteInsMod(port, zigbee.at("install_mode").get<int>());
        cfgZig.SetRemoteAutoTime(port, zigbee.at("search_time").get<int>());
        cfgZig.SetFrameInternal(port, zigbee.at("framing_time").get<int>());
        cfgZig.SetFrameLength(port, zigbee.at("framing_len").get<int>());
        cfgZig.Save();

        auto &mng = ZigbeeManager::GetInstance();
        mng.SetModuleParam(port);
        res.set_status_and_content(status_type::ok, jsResp.dump(),
                                   req_content_type::json);
      } else {
        body.at("Lore").get<nlohmann::json>();
      }
    } catch (const std::exception &e) {
      jsResp["error_code"] = "99";
      jsResp["error_msg"] = "param error";
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
      return;
    }
  }
}

void handleZigbeeNode(request &req, response &res) {
  if (req.get_method() == method_name(GET)) {
    auto port = req.get_query_value("port");
    int add_status;
    try {
      add_status = std::stoi(string(req.get_query_value("add_status")));
    } catch (const std::exception &e) {
      add_status = -1;
    }

    auto &mngZig = ZigbeeManager::GetInstance();
    res.set_status_and_content(status_type::ok,
                               mngZig.NodesInfo(string(port), add_status).dump(),
                               req_content_type::json);
  } else if (req.get_method() == method_name(POST)) {
    auto jsReq = json::parse(req.body());
    json js;
    try {
      auto &mng = ZigbeeManager::GetInstance();
      auto jsesns = jsReq["esn"];
      for (int i = 0; i < jsesns.size(); i++) {
        auto esn = jsesns[i].get<string>();
        mng.DeleteNode(esn, false);
      }

      js["error_code"] = "00";
      js["error_msg"] = "Okay";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
    } catch (const std::exception &e) {
      js["error_code"] = "99";
      js["error_msg"] = "param error";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
      return;
    }

  } else if (req.get_method() == method_name(DEL)) {
    auto jsReq = json::parse(req.body());
    json js;
    try {
      auto &mng = ZigbeeManager::GetInstance();
      auto jsesns = jsReq["esn"];
      for (int i = 0; i < jsesns.size(); i++) {
        auto esn = jsesns[i].get<string>();
        mng.DeleteNode(esn, true);
      }

      js["error_code"] = "00";
      js["error_msg"] = "Okay";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
    } catch (const std::exception &e) {
      js["error_code"] = "99";
      js["error_msg"] = "param error";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
      return;
    }
  }
}

void handleAutoSearch(request &req, response &res) {
  json jsResp;

  jsResp["error_code"] = "00";
  jsResp["error_msg"] = "Okay";

  if (req.get_method() == method_name(GET)) {
    auto port = req.get_query_value("port");

    auto &mngZig = ZigbeeManager::GetInstance();
    res.set_status_and_content(status_type::ok,
                               mngZig.SearchResult(string(port)).dump(),
                               req_content_type::json);
    return;
  }

  if (req.get_method() == method_name(POST)) {
    string bodyStr = string(req.body().begin(), req.body().end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    try {
      string port;
      int action;
      body.at("action").get_to(action);
      body.at("channel").get_to(port);

      auto &zigMng = ZigbeeManager::GetInstance();

      int start_addr = 1;
      int number = 1;
      string name = "";
      body.at("start_addr").get_to(start_addr);
      body.at("name").get_to(name);
      body.at("number").get_to(number);

      zigMng.AutoSearch(port, action, name, number, start_addr);
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
      return;

    } catch (const std::exception &e) {
      jsResp["error_code"] = "99";
      jsResp["error_msg"] = "param error";
      res.set_status_and_content(status_type::ok, jsResp.dump(),
                                 req_content_type::json);
      return;
    }
    jsResp["error_code"] = "99";
    jsResp["error_msg"] = "fail";
    res.set_status_and_content(status_type::ok, jsResp.dump(),
                               req_content_type::json);
  }
}

void InitHttpZigbee(std::shared_ptr<cinatra::http_server> server) {
  ///
  server->set_http_handler<GET, POST>("/api/v1/wireless/channel_info",
                                      handleZigbeeInfo);
  server->set_http_handler<GET, POST>("/api/v1/wireless/auto_search",
                                      handleAutoSearch);

  server->set_http_handler<GET, POST, DEL>("/api/v1/wireless/node",
                                           handleZigbeeNode);
}
