#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Web/System/System.h>
#include <XAssets/Web/UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>
#include <stdexcept>
#include <thread>

#include "../../Version/version.h"

using namespace nlohmann;
using namespace std;
using namespace xassets::util;
using namespace xassets::config;

void handleSystem(request &req, response &res) {
  json rJs;
  if (req.get_method() == "GET") {
#ifdef RAINBOW_C
    string model = "RB-C3214-I1012-D";  //设备型号
#else
    string model = "FAU-A3000-I0404-Dx";  //设备型号
#endif

    std::string hw_version = "RB-C02PRO";
    std::string sys_version = "Debian Kernel-V5.10.110";

    xassets::util::HwAgent::GetInstance().GetVersionInfo(hw_version, sys_version);
    string sw_version = tag_name.substr(0, tag_name.rfind("-"));  //应用软件版本
    sw_version = sw_version.substr(0, sw_version.rfind("-"));

    json data;
    data["model"] = model;
    data["hw_version"] = hw_version;
    data["sys_version"] = sys_version;
    data["sw_version"] = sw_version;
    rJs["data"] = data;
  } else {
    if (0 == access("/dev/i2c-5", F_OK)) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
      return;
    }
#ifdef RAINBOW_C
    rJs["error_code"] = "99";
    rJs["error_msg"] = "未定义操作";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
#endif
    string action = "";
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    try {
      js.at("action").get_to(action);
    } catch (const std::exception &e) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "缺少参数";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    if (action == "reboot") {
      //等待超时再重启
      auto rebootHandler = [&]() {
        std::this_thread::sleep_for(
            std::chrono::seconds(2));  // 等待2s，足够回复resp给网页的时间
        system("reboot");
      };
      std::thread rebootThread(rebootHandler);
      rebootThread.detach();
    } else if (action.compare("restore") == 0) {
      string cfPath = ConfigGlobal::GetInstance().CurrentDir();
      cfPath += "/config";
      Exec::Run("rm -rf " + cfPath);

      //等待超时再重启
      auto rebootHandler = [&]() {
        std::this_thread::sleep_for(
            std::chrono::seconds(2));  // 等待2s，足够回复resp给网页的时间
        system("reboot");
      };
      std::thread rebootThread(rebootHandler);
      rebootThread.detach();
    } else {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "未定义操作";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
  }

  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleUpdate(request &req, response &res) {
  json rJs;
  if (access("/dev/i2c-5", F_OK) == 0) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(),   req_content_type::json);
    return;
  }
#ifdef RAINBOW_C
  rJs["error_code"] = "99";
  rJs["error_msg"] = "未定义操作";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
  return;
#endif
  if (req.get_content_type() == content_type::multipart) {
    auto &files = req.get_upload_files();
    string filePath =
        ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
    for (auto &file : files) {
      rename(file.get_file_path().c_str(), filePath.c_str());
    }

    if (access(filePath.c_str(), F_OK) != 0) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }

    auto GetVersion = [&](string path, string &version) {
      if (access(path.c_str(), F_OK) != 0) {
        return;
      }
      Exec::Run("chmod 777 " + path);
      version = Exec::Run(path + " --version");

      auto index = version.find("V");
      if (index != string::npos) {
        int len = version.find('\n') - index;
        version = version.substr(index, len);
      } else {
        version = "";
      }
    };

    //将升级包解压并将里面的升级脚本覆盖
    string curDir = ConfigGlobal::GetInstance().CurrentDir();
    string upgradeDir = curDir + "upgrade/";
    system(string("rm -rf " + upgradeDir).c_str());
    system(string("mkdir -p " + upgradeDir).c_str());
    system(string("tar -xf " + filePath + " -C " + upgradeDir).c_str());
    system(("rm -rf " + filePath).c_str());

    if (access(string(upgradeDir + "ccbSdk.sh").c_str(), F_OK) == 0) {
      system(string("chmod 777 " + upgradeDir + "ccbSdk.sh").c_str());
      system(string(upgradeDir + "ccbSdk.sh").c_str());
      system(string("rm -rf " + upgradeDir).c_str());
    } else {
      //获取旧版本号
      string versionOld = "";
      GetVersion(curDir + "xassets", versionOld);

      //运行一次获取版本号，然后将文件夹改为版本名称
      string versionNew = "";
      GetVersion(upgradeDir + "xassets", versionNew);

      if (versionNew == "" || versionOld == "" ||
          access(string(upgradeDir + "www").c_str(), F_OK) != 0) {
        //获取不到版本号，或没有www文件夹，升级失败并删除相关文件
        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed";
        system(string("rm -rf " + upgradeDir).c_str());
        res.set_status_and_content(status_type::ok, rJs.dump(),
                                   req_content_type::json);
        return;
      }

      //先删除旧版本路径，预防同一版本多次升级导致文件路径被删除
      system(string("rm -rf " + curDir + "V2.*").c_str());
      system(string("rm -rf " + curDir + "www")
                 .c_str());  //需先删除www，否则软连接创建可能失败
      system(string("rm -rf " + curDir + "xassets").c_str());
      system(string("mv " + upgradeDir + " " + curDir + versionNew).c_str());
      system(string("ln -f " + curDir + versionNew + "/xassets " + curDir +
                    "xassets")
                 .c_str());
      system(string("ln -sf " + curDir + versionNew + "/www " + curDir + "www")
                 .c_str());
    }

    //等待超时再重启
    auto rebootHandler = [&]() {
      std::chrono::seconds(5);  // 等待2s，足够回复resp给网页的时间
      system("sync");
      system("reboot");
    };

    std::thread rebootThread(rebootHandler);
    rebootThread.detach();

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
  } else {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
  }

  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleSystemTime(request &req, response &res) {
  json rJs;
  json data;
  ConfigGlobal &confGbl = ConfigGlobal::GetInstance();
  string tzPath = confGbl.CurrentDir() + "/config/timezone.yaml";
  string syncPath = confGbl.CurrentDir() + "/config/ntp.yaml";
  confGbl.PeelFile("timezone.yaml");
  confGbl.PeelFile("ntp.yaml");
  if (req.get_method() == "GET") {
    data["current_time"] = CTime::GetSystemTime();
    auto syncNode = YAML::LoadFile(syncPath);
    auto getParam = [&](const string &s, int type) {
      auto itm = syncNode[s];
      if (itm.IsDefined() && !itm.IsNull()) {
        switch (type) {
          case 0:
            data[s] = itm.as<std::string>();
            break;
          case 1:
            data[s] = itm.as<int>();
            break;
          case 2:
            data[s] = itm.as<bool>() ? 1 : 0;
            break;
          default:
            break;
        }
      }
    };
    getParam("time_server", 0);
    getParam("last_update_time", 0);
    getParam("update_status", 0);
    getParam("auto_update", 1);

    data["time_zone"] = CTime::GetTimeZone(tzPath);
    rJs["data"] = data;
  } else {
  if (access("/dev/i2c-5", F_OK) == 0) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(),   req_content_type::json);
    return;
  }
#ifdef RAINBOW_C
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
#endif
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    string time = "";
    int time_zone = -1;

    try {
      body.at("time").get_to(time);
      body.at("time_zone").get_to(time_zone);
    } catch (const std::exception &e) {
    }
    if (time.size() > 0) {
      CTime::SetSysTime(time);
    }
    CTime::SetTimeZone(tzPath, time_zone);
  }

  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleTimeNtp(request &req, response &res) {
  nlohmann::json rJs;
  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
  string time_server = "";
  bool auto_update = false;
  bool now_update = false;

  try {
    body.at("time_server").get_to(time_server);
    body.at("auto_update").get_to(auto_update);
    body.at("now_update").get_to(now_update);
  } catch (const std::exception &e) {
  }

  if (time_server.size() == 0) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "ip is null";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  }
  XDUDManager::GetInstance().SetTimeSync(time_server, auto_update, now_update);

  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleMode(request &req, response &res) {
  nlohmann::json rJs;
  nlohmann::json data;
  ConfigGlobal &confGbl = ConfigGlobal::GetInstance();

  if (req.get_method() == "GET") {
    rJs["type"] = confGbl.GetMode();
    // rJs["data"] = data;
  } else {
    if (access("/dev/i2c-5", F_OK) == 0) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "Failed";
      res.set_status_and_content(status_type::ok, rJs.dump(),   req_content_type::json);
      return;
    }
    int type = 0;
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
    try {
      body.at("type").get_to(type);
    } catch (const std::exception &e) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "缺少参数";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    if (type == 1) {
      //清除无线设备数据
      auto &mng = ZigbeeManager::GetInstance();
      mng.DeleteAllNode();
    }
    confGbl.SetMode(type);
  }
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleNorth(request &req, response &res) {
  nlohmann::json rJs;
  nlohmann::json data;
  int protocol;
  ConfigNorth &north = ConfigNorth::GetInstance();

  if (req.get_method() == "GET") {
    auto pro = req.get_query_value("protocol");
    if (pro.empty()) {
      protocol = north.GetLastSetPro();
    } else {
      string tempStr = string(pro.begin(), pro.end());
      protocol = atoi(tempStr.c_str());
    }

    data["protocol"] = protocol;
    switch (protocol) {
      case 1:  // Mqtt
      case 4:
      {
        if (north.GetLastSetPro() != protocol) {
          data = nlohmann::json::object();
          break;
        }
        auto mqtts = north.GetMqttList();
        auto policy = north.GetMqttPolicy();
        data["policy"]["breakPoint"] = policy.breakPoint;
        data["policy"]["continueTime"] = policy.continueTime;
        data["policy"]["pushUnchanged"] = policy.pushUnchanged;
        data["policy"]["pushInterval"] = policy.pushInterval;
        data["policy"]["keepAlive"] = policy.keepAlive;
        data["configs"] = nlohmann::json::array();
        auto &northMang = xassets::north::NorthManager::GetInstance();
        for (const auto& mqtt : mqtts) {
          nlohmann::json item;
          item["ip"] = mqtt.ip;
          item["port"] = mqtt.port;
          item["sys_name"] = mqtt.name;
          item["sys_id"] = mqtt.id;
          item["north_id"] = mqtt.northId;
          string key = mqtt.ip + ":" + mqtt.port;
          item["status"] = northMang.GetStatus(key);
          data["configs"].push_back(item);
        }
        if (!mqtts.empty()) {
          const auto& mqtt = mqtts.front();
          data["ip"] = mqtt.ip;
          data["port"] = mqtt.port;
          data["sys_name"] = mqtt.name;
          data["sys_id"] = mqtt.id;
          data["north_id"] = mqtt.northId;
          data["status"] = northMang.GetStatus(mqtt.ip + ":" + mqtt.port);
        } else {
          data["ip"] = "";
          data["port"] = "";
          data["sys_name"] = "";
          data["sys_id"] = "";
          data["north_id"] = "";
          data["status"] = "NOT_FOUND";
        }
        break;
      }
      case 2:  // Http
      {
        if (north.GetLastSetPro() != 2) {
          data = nlohmann::json::object();
          break;
        }
        string user, password;
        north.GetHttp(user, password);
        data["north_id"] = north.GetHttpNorthId();
        data["user"] = user;
        data["password"] = password;
        break;
      }
      case 3:  // SDK
      {
        if (north.GetLastSetPro() != 3) {
          data = nlohmann::json::object();
          break;
        }
        string ip;
        int port = 0;
        north.GetSDK(ip, port);
        data["north_id"] = north.GetSDKNorthId();
        data["ip"] = ip;
        data["port"] = port;
        break;
      }
      default:
        break;
    }
    rJs["data"] = data;
  } else {
    // if (access("/dev/i2c-5", F_OK) == 0) {
    //   rJs["error_code"] = "99";
    //   rJs["error_msg"] = "Failed";
    //   res.set_status_and_content(status_type::ok, rJs.dump(),   req_content_type::json);
    //   return;
    // }
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    nlohmann::json body;
    try {
      body = nlohmann::json::parse(bodyStr.c_str());
    } catch (const std::exception &e) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "参数格式错误";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    if (!body.is_object()) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "一次只能新增一个北向";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    try {
      body.at("protocol").get_to(protocol);
    } catch (const std::exception &e) {
      rJs["error_code"] = "99";
      rJs["error_msg"] = "缺少参数";
      res.set_status_and_content(status_type::ok, rJs.dump(),
                                 req_content_type::json);
      return;
    }
    switch (protocol) {
      case 1:  // Mqtt
      case 4:
      {
        string ip, sys_name, northId, action = "update";
        int port = 0;
        try {
          if (body.contains("action")) {
            body.at("action").get_to(action);
          }
          if (body.contains("north_id")) {
            body.at("north_id").get_to(northId);
          }
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (action != "add" && action != "update" &&
            action != "delete") {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        const int activeProtocol = north.GetLastSetPro();
        if ((action == "add" || action == "update") &&
            activeProtocol != 0 && activeProtocol != protocol) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "其他北向已启用，请先删除当前北向";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        try {
          if (action != "delete" || northId.empty()) {
            body.at("ip").get_to(ip);
            body.at("port").get_to(port);
          }
          if (action != "delete") {
            body.at("sys_name").get_to(sys_name);
          }
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "缺少参数";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        auto &northMang = xassets::north::NorthManager::GetInstance();
        if (action == "delete") {
          if (!northId.empty()) {
            for (const auto& item : north.GetMqttList()) {
              if (item.northId == northId) {
                ip = item.ip;
                port = std::atoi(item.port.c_str());
                break;
              }
            }
          }
          const bool deleted = northId.empty()
                                   ? north.DeleteMqtt(ip, port)
                                   : north.DeleteMqtt(northId);
          if (!deleted) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "北向不存在";
            res.set_status_and_content(status_type::ok, rJs.dump(),
                                       req_content_type::json);
            return;
          }
          northMang.ApplyMqttPolicy();
          northMang.RefreshNorth();
          data["key"] = ip + ":" + std::to_string(port);
          data["north_id"] = northId;
          data["status"] = "RELOADING";
          rJs["data"] = data;
          break;
        }
        MqttConfig mqtt;
        mqtt.ip = ip;
        mqtt.port = std::to_string(port);
        mqtt.name = sys_name;
        MqttPolicy policy = north.GetMqttPolicy();
        const MqttPolicy previousPolicy = policy;
        MqttConfig previousMqtt;
        bool previousMqttFound = false;
        if (action == "update") {
          for (const auto& item : north.GetMqttList()) {
            const bool matches =
                !northId.empty()
                    ? item.northId == northId
                    : item.ip == ip && item.port == mqtt.port;
            if (matches) {
              previousMqtt = item;
              previousMqttFound = true;
              break;
            }
          }
        }
        const auto& policyBody =
            body.contains("policy") ? body.at("policy") : body;
        try {
          if (!policyBody.is_object()) {
            throw std::runtime_error("policy must be an object");
          }
          if (policyBody.contains("breakPoint")) {
            policyBody.at("breakPoint").get_to(policy.breakPoint);
          }
          if (policyBody.contains("continueTime")) {
            policyBody.at("continueTime").get_to(policy.continueTime);
          }
          if (policyBody.contains("pushUnchanged")) {
            policyBody.at("pushUnchanged").get_to(policy.pushUnchanged);
          } else if (policyBody.contains("pushIntervalEnable")) {
            policyBody.at("pushIntervalEnable")
                .get_to(policy.pushUnchanged);
          }
          if (policyBody.contains("pushInterval")) {
            policyBody.at("pushInterval").get_to(policy.pushInterval);
          }
          if (policyBody.contains("keepAlive")) {
            policyBody.at("keepAlive").get_to(policy.keepAlive);
          }
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "北向扩展参数格式错误";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if ((policy.breakPoint != 0 && policy.breakPoint != 1) ||
            policy.continueTime <= 0 ||
            (policy.pushUnchanged != 0 && policy.pushUnchanged != 1) ||
            policy.pushInterval <= 0 ||
            policy.keepAlive <= 0) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "MQTT策略参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (action == "add") {
          int index = north.AddMqtt(mqtt, protocol);
          if (index < 0) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "北向地址重复、参数无效或已达到3个";
            res.set_status_and_content(status_type::ok, rJs.dump(),
                                       req_content_type::json);
            return;
          }
          north.SetMqttPolicy(policy);
          northMang.ApplyMqttPolicy();
          northMang.RefreshNorth();
          auto added = north.GetMqtt(index);
          data["key"] = ip + ":" + std::to_string(port);
          data["north_id"] = added.northId;
          data["status"] = "RELOADING";
          rJs["data"] = data;
        } else {
          const bool updated = northId.empty()
                                   ? north.SetMqtt(mqtt, protocol)
                                   : north.SetMqtt(northId, mqtt, protocol);
          if (!updated) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "北向不存在或地址重复";
            res.set_status_and_content(status_type::ok, rJs.dump(),
                                       req_content_type::json);
            return;
          }
          north.SetMqttPolicy(policy);
          northMang.ApplyMqttPolicy();
          const bool mqttConnectionChanged =
              !previousMqttFound || previousMqtt.ip != mqtt.ip ||
              previousMqtt.port != mqtt.port ||
              previousMqtt.name != mqtt.name ||
              activeProtocol != protocol;
          const bool keepAliveChanged =
              previousPolicy.keepAlive != policy.keepAlive;
          if (mqttConnectionChanged || keepAliveChanged) {
            northMang.RefreshNorth();
          }
          if (northId.empty()) {
            for (const auto& item : north.GetMqttList()) {
              if (item.ip == ip && item.port == std::to_string(port)) {
                northId = item.northId;
                break;
              }
            }
          }
          data["key"] = ip + ":" + std::to_string(port);
          data["north_id"] = northId;
          data["status"] =
              mqttConnectionChanged || keepAliveChanged
                  ? "RELOADING"
                  : northMang.GetStatus(ip + ":" + std::to_string(port));
          rJs["data"] = data;
        }
        break;
      }
      case 2:  // Http
      {
        string action = "update", northId;
        try {
          if (body.contains("action")) {
            body.at("action").get_to(action);
          }
          if (body.contains("north_id")) {
            body.at("north_id").get_to(northId);
          }
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (action == "delete") {
          if (!north.DisableHttpControl(northId)) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "HTTP北向不存在或删除失败";
            res.set_status_and_content(status_type::ok, rJs.dump(),
                                       req_content_type::json);
            return;
          }
          data["north_id"] = north.GetHttpNorthId();
          rJs["data"] = data;
          break;
        }
        if (action != "add" && action != "update") {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        const int activeProtocol = north.GetLastSetPro();
        if (activeProtocol != 0 && activeProtocol != 2) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "其他北向已启用，请先删除当前北向";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (!north.GetMqttList().empty()) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "MQTT北向已配置，请先删除全部MQTT北向";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        string user, password;
        try {
          body.at("user").get_to(user);
          body.at("password").get_to(password);
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "缺少参数";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (!north.SetHttp(user, password,
                           action == "add" ? "" : northId)) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "HTTP北向不存在";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        data["north_id"] = north.GetHttpNorthId();
        rJs["data"] = data;
        break;
      }
      case 3:  // SDK
      {
        string action = "update", ip, northId;
        int port = 0;
        try {
          if (body.contains("action")) {
            body.at("action").get_to(action);
          }
          if (body.contains("north_id")) {
            body.at("north_id").get_to(northId);
          }
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (action == "delete") {
          if (!north.DisableSDK(northId)) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "SDK北向不存在或删除失败";
            res.set_status_and_content(status_type::ok, rJs.dump(),
                                       req_content_type::json);
            return;
          }
          data["north_id"] = north.GetSDKNorthId();
          rJs["data"] = data;
          break;
        }
        if (action != "add" && action != "update") {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "action参数无效";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        const int activeProtocol = north.GetLastSetPro();
        if (activeProtocol != 0 && activeProtocol != 3) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "其他北向已启用，请先删除当前北向";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (!north.GetMqttList().empty()) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "MQTT北向已配置，请先删除全部MQTT北向";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        try {
          body.at("ip").get_to(ip);
          body.at("port").get_to(port);
        } catch (const std::exception &e) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "缺少参数";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        if (!north.SetSDK(ip, port, action == "add" ? "" : northId)) {
          rJs["error_code"] = "99";
          rJs["error_msg"] = "SDK北向不存在";
          res.set_status_and_content(status_type::ok, rJs.dump(),
                                     req_content_type::json);
          return;
        }
        data["north_id"] = north.GetSDKNorthId();
        data["ip"] = ip;
        data["port"] = port;
        rJs["data"] = data;
        auto &northMang = xassets::north::NorthManager::GetInstance();
        northMang.UpdateNorth("DUMMY", 0, 3);
        break;
      }
      default:
        break;
    }
  }
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleKeepAlive(request &req, response &res) {
  nlohmann::json rJs;
  nlohmann::json data;
  rJs["error_code"] = "00";
  rJs["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void InitHttpSystem(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, POST>("/api/v1/system", handleSystem, check_m{},
                                      log_m{});
  server->set_http_handler<POST>("/api/v1/system/update", handleUpdate,
                                 check_m{}, log_update{});
  server->set_http_handler<GET, PUT>("/api/v1/system/time", handleSystemTime,
                                     check_m{}, log_m{});
  server->set_http_handler<PUT>("/api/v1/system/ntp", handleTimeNtp, check_m{},
                                log_m{});
  server->set_http_handler<GET, PUT, POST>("/api/v1/product", handleMode,
                                           check_m{}, log_m{});
  server->set_http_handler<GET, POST>("/api/v1/system/north", handleNorth,
                                      check_m{}, log_m{});

  server->set_http_handler<GET>("/keep_alive", handleKeepAlive, check_m{});
}
