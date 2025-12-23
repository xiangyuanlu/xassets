#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/Auth/Auth.h>
#include <XAssets/Web/Debug/Debug.h>
#include <XAssets/Web/Debug/OrderTest.h>
#include <XAssets/Web/Debug/SerialTest.h>
#include <XAssets/Web/NetManager/NetManager.h>
#include <XAssets/Web/Realtime/Realtime.h>
#include <XAssets/Web/StripManager/StripManager.h>
#include <XAssets/Web/System/System.h>
#include <XAssets/Web/Tencent/Tencent.h>
#include <XAssets/Web/WebAPI.h>
#include <XAssets/Web/Wireless/Zigbee.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;
using namespace xassets::config;
using namespace cinatra;
namespace xassets {
namespace web {

WebAPI::WebAPI() {
  server =
      std::make_shared<http_server>(std::thread::hardware_concurrency() + 2);
  ConfigGlobal& confGbl = ConfigGlobal::GetInstance();

  server->enable_http_cache(false);  // set global cache
  server->set_res_cache_max_age(86400);
  server->set_cache_max_age(86400);

  server->set_static_dir(confGbl.GetWWWPath());
  server->set_upload_dir(confGbl.GetUploadPath());

  server->set_download_check([](request &req, response &res) -> bool {
      //下载文件根据不同url，先生成对应文件
      auto url = string(req.get_url());
      if (url.find("..") != string::npos || url.find("passwd") != string::npos|| url.find("shadow") != string::npos) {
        return false;
      }
      if (url.find("abnormal_dev.csv") != string::npos) {
          handleStripAbnormal(req, res);
      }
      return true;
  });

  server->set_upload_check([](request& req, response& res) -> bool {
    auto url = req.get_url();

    if (url == "/api/v1/manage/strip/firmware" ||
        url == "/api/v1/system/update") {
      return true;
    }
    return false;
  });

  server->set_http_handler<GET>(
      "/", [](request& req, response& res) { res.redirect("/index.html"); });

  server->set_validate(1024*1024, [](request &req) -> bool{
    auto url = string(req.get_url());
    if (url.find("..") != string::npos || url.find("passwd") != string::npos|| url.find("shadow") != string::npos) {
      return false;
    }
    return true;
    });
  InitAuth(server);
  InitRealtime(server);
  InitStripManager(server);

  InitHttpNetManager(server);
  InitHttpDebug(server);
  InitHttpSystem(server);
  InitHttpOrderTest(server);
  InitHttpCOMTest(server);
  InitHttpZigbee(server);
  InitTencentSDK(server);

  if (server->listen(confGbl.GetWebIP(), confGbl.GetWebPort())) {
    std::thread trdHttp([&] { server->run(); });
    trdHttp.detach();
  }
}

WebAPI::~WebAPI() {}
WebAPI& WebAPI::GetInstance() {
  static WebAPI api;
  return api;
}

}  // namespace web
}  // namespace xassets