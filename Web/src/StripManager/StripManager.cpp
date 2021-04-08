
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/FirmwareManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Web/StripManager/StripManager.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <cstdio>
#include <vector>

using namespace cinatra;
using namespace xassets::biz;
using namespace xassets::config;
using json = nlohmann::json;

void handleStrip(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    auto pPort = string(req.get_query_value("primary_port"));
    auto sPort = string(req.get_query_value("standby_port"));
    auto cSts = string(req.get_query_value("collect_status"));
    auto devAddr = string(req.get_query_value("device_addr"));

    json jsList;
    auto strips =
        AssetsManager::GetInstance().GetStrips(pPort, sPort, cSts, devAddr);

    for (auto s : strips) {
      jsList.push_back(s->ToJson());
    }

    js["data"]["list"] = jsList;
    js["data"]["total"] = strips.size();
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  } else if (method == method_name(POST)) {
    auto jsReq = json::parse(req.body());

    auto com1 = jsReq["primary_port"].get<std::string>();
    auto com2 = jsReq["standby_port"].get<std::string>();
    auto addrStart = std::atoi(jsReq["addr_start"].get<string>().c_str());
    auto addrEnd = std::atoi(jsReq["addr_end"].get<string>().c_str());
    auto name = jsReq["name_prefix"].get<std::string>();
    auto version = jsReq["version"].get<std::string>();
    auto install_mode = jsReq["install_mode"].get<int>();

    auto& assetsMng = AssetsManager::GetInstance();

    int okNUm = 0;
    int failNum = 0;
    for (auto addr = addrStart; addr <= addrEnd; addr++) {
      auto rc =
          assetsMng.AddStrip(com1, com2, addr, name + std::to_string(addr),
                             version, install_mode);  // - addrStart + 1
      if (rc == 0) {
        okNUm++;
      } else {
        failNum++;
      }
    }
    json js;
    js["data"]["ok_num"] = okNUm;
    js["data"]["fail_num"] = failNum;
    if (okNUm > 0) {
      js["error_code"] = "00";
    } else {
      js["error_code"] = "99";
    }

    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);

  } else if (method == method_name(DEL)) {
    auto jsReq = json::parse(req.body());

    vector<string> esns;

    auto jsesns = jsReq["esn"];
    for (int i = 0; i < jsesns.size(); i++) {
      esns.push_back(jsesns[i].get<string>());
    }
    auto& mng = AssetsManager::GetInstance();

    mng.DeleteStrips(esns);
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  }
}

void handleStripStatus(request& req, response& res) {
  auto jsReq = json::parse(req.body());

  vector<string> esns;

  auto sts = jsReq["is_collect"].get<bool>();
  auto jsesns = jsReq["esns"];
  for (int i = 0; i < jsesns.size(); i++) {
    esns.push_back(jsesns[i].get<string>());
  }

  auto& mng = AssetsManager::GetInstance();

  mng.EnableCollect(esns, sts);
  json js;
  js["error_code"] = "00";
  js["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}
void handleStripReplace(request& req, response& res) {
  auto jsReq = json::parse(req.body());

  string esn = jsReq["id"].get<string>();
  auto& mng = AssetsManager::GetInstance();
  int rc = mng.UpdateAssetID(esn);
  json js;
  if (rc == 0) {
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
  } else {
    js["error_code"] = "99";
    js["error_msg"] = "error code:" + std::to_string(rc);
  }

  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}
void handleStripUpdate(request& req, response& res) {
  auto jsReq = json::parse(req.body());

  string rid = jsReq["id"].get<string>();
  string ens = jsReq["esn"].get<string>();
  int insMod = jsReq["install_mode"].get<int>();
  int retry = jsReq["retry"].get<int>();
  string namePrefix = jsReq["name_prefix"].get<string>();
  auto& mng = AssetsManager::GetInstance();
  int rc = mng.UpdateAssetID(ens, rid, insMod, retry, namePrefix);
  json js;
  if (rc == 0) {
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
  } else {
    js["error_code"] = "99";
    js["error_msg"] = "error code:" + std::to_string(rc);
  }

  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}

void handleStripFirmware(request& req, response& res) {
  auto& files = req.get_upload_files();

  for (auto& file : files) {
    rename(
        file.get_file_path().c_str(),
        (ConfigGlobal::GetInstance().GetUploadPath() + "/strip.firm").c_str());
  }

  FirmwareManager::GetInstance().Reload();
  json js;

  js["error_code"] = "00";
  js["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}

void handleStripUpgrade(request& req, response& res) {
  auto method = req.get_method();
  json js;

  if (method == method_name(GET)) {
    auto progress = FirmwareManager::GetInstance().UpgradeSts();
    js["data"]["progress"] = std::get<0>(progress);
    js["data"]["ok_num"] = std::get<1>(progress);
    js["data"]["fail_num"] = std::get<2>(progress);
  } else if (method == method_name(POST)) {
    json jsReq = json::parse(req.body());
    auto jsEsns = jsReq["esns"];
    std::vector<string> vecESN;
    for (auto jsesn : jsEsns) {
      vecESN.push_back(jsesn.get<string>());
    }

    FirmwareManager::GetInstance().Upgrade(vecESN);
  }

  js["error_code"] = "00";
  js["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}

void InitStripManager(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/api/v1/manage/strip", handleStrip,
                                           check_m{}, log_m{});
  server->set_http_handler<PUT>("/api/v1/manage/strip/status",
                                handleStripStatus, check_m{}, log_m{});

  server->set_http_handler<PUT>("/api/v1/manage/strip/replace",
                                handleStripReplace, check_m{}, log_m{});
  server->set_http_handler<PUT>("/api/v1/manage/strip/update",
                                handleStripUpdate, check_m{}, log_m{});
  server->set_http_handler<POST>("/api/v1/manage/strip/firmware",
                                 handleStripFirmware);

  server->set_http_handler<GET, POST>("/api/v1/manage/strip/upgrade",
                                      handleStripUpgrade, check_m{}, log_m{});
}