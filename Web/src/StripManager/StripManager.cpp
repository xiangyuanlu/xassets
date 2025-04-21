
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/FirmwareManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigStrip.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Web/StripManager/StripManager.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <cstdio>
#include <iostream>
#include <mutex>
#include <vector>
using namespace cinatra;
using namespace xassets::biz;
using namespace xassets::config;
using json = nlohmann::json;

static std::mutex addMtx;
static nlohmann::json addJsParam;
static volatile int addSts =
    -1;                      // 1:adding 0:finished,-1 not start -2 canceled
static int addProgress = 0;  //[0-100]
static int addFaild = 0;
static int addOK = 0;
static std::string addMsg = "";
void handleStrip(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";

    int port_num = ConfigPort::GetInstance().PortNum();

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
    js["data"]["port_count"] = port_num;
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  } else if (method == method_name(POST)) {
    auto jsReq = json::parse(req.body());

#ifdef RAINBOW_C
    auto cmd_exec = [](std::string& rcmd, std::string& result) {
      FILE* stream = NULL;
      stream = popen(rcmd.c_str(), "r");  //以只读方式打开
      if (stream == NULL) {               //判断是否打开失败
        return false;
      }

      char buffer[1024];
      memset(buffer, 0, sizeof(buffer));
      while (fgets(buffer, sizeof(buffer), stream) != NULL) {  //循环读取
        if (buffer[strlen(buffer) - 1] == '\n' ||
            buffer[strlen(buffer) - 1] == '\r') {
          buffer[strlen(buffer) - 1] = '\0';
        }
        result += buffer;
        memset(buffer, 0, sizeof(buffer));
      }

      pclose(stream);
    };

    std::string cmd = "ps -ef |grep xassets |grep -v grep | awk '{print $2}'";
    std::string pid, pid1;
    cmd_exec(cmd, pid);
    std::string com1 = jsReq["primary_port"].get<std::string>();
    if (com1.size() > 3) {
      com1 = "/dev/ttymxc" + com1.substr(3, com1.size() - 3);
    }
    cmd = "fuser " + com1;
    cmd_exec(cmd, pid1);

    bool isUsed = false;
    if (pid1.size() >= 3) {  //有进程占用，可能是xassets自身
      auto vec = cinatra::split(pid1, " ");
      if (vec.size() > 2) {
        isUsed = true;  //有其他进程占用
      } else {
        if (vec[0] != pid) {
          isUsed = true;  //有其他进程占用
        }
      }
    }

    if (isUsed) {
      json js;
      js["error_code"] = "-2";

      js["error_msg"] = "串口被占用";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
      return;
    }

#endif
    std::lock_guard<std::mutex> lock(addMtx);

    if (addSts <= 0) {
      // start a new add thread
      addSts = 1;
      addProgress = 0;
      addJsParam = jsReq;
      addFaild = 0;
      addOK = 0;
      addMsg = "";

      std::thread trdAddStrip = std::thread([&] {
        auto com1 = addJsParam["primary_port"].get<std::string>();
        auto com2 = addJsParam["standby_port"].get<std::string>();
        auto addrStart =
            std::atoi(addJsParam["addr_start"].get<string>().c_str());
        auto addrEnd = std::atoi(addJsParam["addr_end"].get<string>().c_str());
        auto name = addJsParam["name_prefix"].get<std::string>();
        auto version = addJsParam["version"].get<std::string>();
        auto install_mode = addJsParam["install_mode"].get<int>();

        auto& assetsMng = AssetsManager::GetInstance();

        for (auto addr = addrStart; addr <= addrEnd; addr++) {
          if (addSts < 0) {
            break;
          }
          {
            // std::lock_guard<std::mutex> lock(addMtx);
            addMsg = "正在添加地址为" + std::to_string(addr) + "的资产条";
          }
          auto rc =
              assetsMng.AddStrip(com1, com2, addr, name + std::to_string(addr),
                                 version, install_mode);  // - addrStart + 1
          if (rc == 0) {
            addOK++;
          } else {
            addFaild++;
          }
          addProgress =
              ((addr - addrStart) + 1.0f) * 100 / (addrEnd - addrStart + 1);
        }
        addProgress = 100;
        if (addSts > 0) {
          addSts = 0;
        }

        ConfigStrip::GetInstance().FileChange();
        ConfigStrip::GetInstance().Save();
      });
      trdAddStrip.detach();

      json js;
      js["error_code"] = "00";

      js["error_msg"] = "OK";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
    } else {
      json js;
      js["error_code"] = "-1";

      js["error_msg"] = "strip is adding";
      res.set_status_and_content(status_type::ok, js.dump(),
                                 req_content_type::json);
    }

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

void handleStripAdd(request& req, response& res) {
  auto method = req.get_method();
  if (method == method_name(GET)) {
    // get status
    json js;
    std::string msg;
    js["error_code"] = "00";
    {
      // std::lock_guard<std::mutex> lock(addMtx);
      msg = addMsg;
    }
    js["error_msg"] = msg;
    js["status"] = addSts;
    js["progress"] = addProgress;
    js["cnt_ok"] = addOK;
    js["cnt_fail"] = addFaild;
    js["param"] = addJsParam;
    res.set_status_and_content(status_type::ok, js.dump(),
                               req_content_type::json);
  } else {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "OK";
    addSts = -2;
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
  int rc = 0;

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

    rc = FirmwareManager::GetInstance().Upgrade(vecESN);
  }
  // rc less than zero means upgrade illegal
  if (0 == rc) {
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
  } else {
    js["error_code"] = "99";
    js["error_msg"] = "assets do not suport current firmware version, rc=" +
                      std::to_string(rc);
  }
  res.set_status_and_content(status_type::ok, js.dump(),
                             req_content_type::json);
}

void InitStripManager(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST, DEL>("/api/v1/manage/strip", handleStrip,
                                           check_m{}, log_m{});
  server->set_http_handler<GET, DEL>("/api/v1/manage/strip_add", handleStripAdd,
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