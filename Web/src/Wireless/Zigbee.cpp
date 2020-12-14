
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/Transfer/ZigbeeChannel.h>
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
    auto port = string(req.get_query_value("channel"));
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
    jsZigbee["install_mode"] = cfgZig.GetRemoteInsMod(port);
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
  }
}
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
  ///
  server->set_http_handler<GET, POST>("/api/v1/wireless/channel_info",
                                      handleZigbeeInfo);
  server->set_http_handler<GET, POST>("/api/v1/wireless/auto_search",
                                      handleAutoSearch);
}
