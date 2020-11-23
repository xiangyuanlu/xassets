#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Web/System/System.h>
#include <XAssets/Util/Network.h>
#include <XAssets/North/NorthManager.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>
#include <thread>
#include "../../Version/version.h"

using namespace nlohmann;
using namespace std;
using namespace xassets::util;
using namespace xassets::config;


void handleSystem(request &req, response &res) {
    json rJs;
    if (req.get_method() == "GET") {
        string model = "FAU-A3000-I0404-Dx";        //设备型号
        string hw_version = Exec::Run("cat /opt/hw_ver.log | grep HardWareVersion |  awk -F \"\\\"\" '{print $2}'");  //硬件版本
        string sys_version = Exec::Run("cat /opt/hw_ver.log | grep KernelVersion |  awk -F \"\\\"\" '{print $2}'");  //操作系统版本
        string sw_version = tag_name.substr(0, tag_name.rfind("-"));   //应用软件版本
        sw_version = sw_version.substr(0, sw_version.rfind("-"));

        json data;
        data["model"] = model;
        data["hw_version"] = hw_version;
        data["sys_version"] = sys_version;
        data["sw_version"] = sw_version;
        rJs["data"] = data;
    } else {
        string action = "";
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        try {
            js.at("action").get_to(action);
        } catch (const std::exception& e) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "缺少参数";
            res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
            return;
        }
        if (action == "reboot") {
            //等待超时再重启
            auto rebootHandler = [&]() {
                std::this_thread::sleep_for(std::chrono::seconds(2));  // 等待2s，足够回复resp给网页的时间
                system("reboot");
            };
            std::thread rebootThread(rebootHandler);
            rebootThread.detach();
        } else if (action == "restroe") {
            string cfPath = ConfigGlobal::GetInstance().CurrentDir();
            cfPath += "/config";
            Exec::Run("rm -rf " + cfPath);
            //恢复网络设置
            //Network::ResetNetWork();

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
            res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        }
    }

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
}

void handleUpdate(request &req, response &res) {
    json rJs;
    if (req.get_content_type() == content_type::multipart) {
        auto &files = req.get_upload_files();
        string filePath = ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
        for (auto &file : files) {
            rename( file.get_file_path().c_str(), filePath.c_str());
        }

        //解压数据
        if (access("/xbrother/data/upload/upgrade.tgz", F_OK) != 0) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "Failed";
            res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
            return;
        }

        //等待超时再重启
        auto rebootHandler = [&]() {
            string path = ConfigGlobal::GetInstance().GetUploadPath() + "/upgrade.tgz";
            //将升级包解压并将里面的升级脚本覆盖
            Exec::Run("mkdir -p /xbrother/data/xassets_up");
            Exec::Run("gunzip -c " + path + "  | tar xvf - -C /xbrother/data/xassets_up/");
            if (access("/xbrother/data/xassets_up/xassets", F_OK) == 0) {
                Exec::Run("rm -rf /xbrother/app/xassets");
                Exec::Run("cp /xbrother/data/xassets_up/xassets /xbrother/app/");
            }
            if (access("/xbrother/data/xassets_up/www", F_OK) == 0) {
                Exec::Run("rm -rf /xbrother/app/www");
                Exec::Run("cp -r /xbrother/data/xassets_up/www /xbrother/app/");
            }
            if (access("/xbrother/data/xassets_up/config", F_OK) == 0) {
                Exec::Run("rm -rf /xbrother/app/config");
            }

            //Exec::Run("chmod 777 /xbrother/app/xassets");
            Exec::Run("rm -rf /xbrother/data/xassets_up/");
            Exec::Run("rm -rf " + path);
            std::chrono::seconds(2);  // 等待2s，足够回复resp给网页的时间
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

    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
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
                if (type == 0) {
                    data[s] = itm.as<std::string>();
                } else {
                    data[s] = itm.as<int>();
                }
            }
        };
        getParam("time_server", 0);
        getParam("last_update_time", 0);
        getParam("update_status", 1);
        getParam("auto_update", 1);

        data["time_zone"] = CTime::GetTimeZone(tzPath);
        rJs["data"] = data;
    } else {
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
        CTime::SetSysTime(time);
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
    bool auto_update;
    bool now_update;

    try {
        body.at("time_server").get_to(time_server);
        body.at("auto_update").get_to(auto_update);
        body.at("now_update").get_to(now_update);
    } catch (const std::exception &e) {
    }

    ConfigGlobal &confGbl = ConfigGlobal::GetInstance();
    string fullPath = confGbl.CurrentDir() + "/config/ntp.yaml";
    confGbl.PeelFile("ntp.yaml");
    auto nodeYml = YAML::LoadFile(fullPath);
    nodeYml["time_server"] = time_server;
    nodeYml["auto_update"] = auto_update;

    if (now_update) {
        string strCmd = "/usr/bin/ntpdate -b " + time_server + " && hwclock -uw";
        string strRet = Exec::Run(strCmd);
        if (strRet.find("no server") == string::npos) {
            nodeYml["update_status"] = 1;
        } else {
            nodeYml["update_status"] = 0;
        }
        nodeYml["last_update"] = CTime::GetSystemTime();
    }

    if (auto_update) {  // start thread sync time
        do {
            auto thread_status = nodeYml["thread_status"];
            if (thread_status && thread_status.as<int>() == 1) {
                break;
            }
            nodeYml["thread_status"] = 1;

            auto syncTimeHandler = [&]() {
                std::chrono::seconds(2);
                string filePath =
                        ConfigGlobal::GetInstance().CurrentDir() + "/config/ntp.yaml";
                while (true) {
                    auto ntpYml = YAML::LoadFile(filePath);
                    int auto_u = ntpYml["auto_update"].as<int>();
                    if (!auto_u) {
                        ntpYml["thread_status"] = 0;
                        std::ofstream fo(filePath);
                        fo << ntpYml;
                        break;
                    }
                    string server = ntpYml["server"].as<string>();

                    string strCmd = "/usr/bin/ntpdate -b " + server + " && hwclock -uw";
                    string strRet = Exec::Run(strCmd);
                    if (strRet.find("no server") == string::npos) {
                        ntpYml["update_status"] = 1;
                    } else {
                        ntpYml["update_status"] = 0;
                    }
                    ntpYml["ntp"]["last_update"] = CTime::GetSystemTime();
                    std::ofstream fo(filePath);
                    fo << ntpYml;
                    std::chrono::seconds(3600);  // 1h sync time
                }
            };
            std::thread syncTimeThread(syncTimeHandler);
            syncTimeThread.detach();
        } while (false);
    }

    std::ofstream fout(fullPath);
    fout << nodeYml;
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
        //rJs["data"] = data;
    } else {
        auto type = req.get_query_value("type");
        string tempStr = string(type.begin(), type.end());
        confGbl.SetMode(atoi(tempStr.c_str()));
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
    ConfigNorth& north = ConfigNorth::GetInstance();

    if (req.get_method() == "GET") {
        auto pro = req.get_query_value("protocol");
        string tempStr = string(pro.begin(), pro.end());
        protocol = atoi(tempStr.c_str());
        switch (protocol) {
            case 1://Mqtt
            {
                //string ip, sys_name, sys_id;
                int port = 0;
                auto mqtt = north.GetMqtt(0);
                //north.GetMqtt(ip, port, sys_name, sys_id);
                data["ip"] = std::get<0>(mqtt);
                data["port"] = std::get<1>(mqtt);
                data["sys_name"] = std::get<2>(mqtt);
                data["sys_id"] = std::get<3>(mqtt);
                break;
            }
            case 2://Http
            {
                string user, password;
                north.GetHttp(user, password);
                data["user"] = user;
                data["password"] = password;
                break;
            }
            case 3://SDK
            {
                string ip;
                int port = 0;
                north.GetSDK(ip, port);
                data["ip"] = ip;
                data["port"] = port;
                break;
            }
            default:
                break;
        }
        rJs["data"] = data;
    } else {
        auto sv = req.body();
        string bodyStr = string(sv.begin(), sv.end());
        nlohmann::json body = nlohmann::json::parse(bodyStr.c_str());
        try {
            body.at("protocol").get_to(protocol);
        } catch (const std::exception &e) {
            rJs["error_code"] = "99";
            rJs["error_msg"] = "缺少参数";
            res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
            return;
        }
        switch (protocol) {
            case 1://Mqtt
            {
                string ip, sys_name;
                int port = 0;
                try {
                    body.at("ip").get_to(ip);
                    body.at("sys_name").get_to(sys_name);
                    body.at("port").get_to(port);
                } catch (const std::exception &e) {
                    rJs["error_code"] = "99";
                    rJs["error_msg"] = "缺少参数";
                    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
                    return;
                }
                auto mqtt = north.GetMqtt(0);
                string key = std::get<0>(mqtt) + ":" + std::get<1>(mqtt);
                north.SetMqtt(ip, port, sys_name);
                auto& northMang = xassets::north::NorthManager::GetInstance();
                northMang.UpdateNorth(key, 0);
                break;
            }
            case 2://Http
            {
                string user, password;
                try {
                    body.at("user").get_to(user);
                    body.at("password").get_to(password);
                } catch (const std::exception &e) {
                    rJs["error_code"] = "99";
                    rJs["error_msg"] = "缺少参数";
                    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
                    return;
                }
                north.SetHttp(user, password);
                break;
            }
            case 3://SDK
            {
                string ip;
                int port = 0;
                try {
                    body.at("ip").get_to(ip);
                    body.at("port").get_to(port);
                } catch (const std::exception &e) {
                    rJs["error_code"] = "99";
                    rJs["error_msg"] = "缺少参数";
                    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
                    return;
                }
                north.SetSDK(ip, port);
                data["ip"] = ip;
                data["port"] = port;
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

void InitHttpSystem(std::shared_ptr <cinatra::http_server> server) {
    server->set_http_handler<GET, POST>("/api/v1/system", handleSystem);
    server->set_http_handler<POST>("/api/v1/system/update", handleUpdate);
    server->set_http_handler<GET, PUT>("/api/v1/system/time", handleSystemTime);
    server->set_http_handler<PUT>("/api/v1/system/ntp", handleTimeNtp);
    server->set_http_handler<GET, PUT, POST>("/api/v1/product", handleMode);
    server->set_http_handler<GET, POST>("/api/v1/system/north", handleNorth);
}
