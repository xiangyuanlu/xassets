#include <XAssets/Web/NetManager/IpBond.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Util/Network.h>
#include <cmrc/cmrc.hpp>
#include <cinatra/nlohmann_json.hpp>

#include <fcntl.h>
#include <fstream>
#include <thread>

using namespace std;
using namespace xassets::util;
using namespace nlohmann;

CMRC_DECLARE(script);
CMRC_DECLARE(misc);

void handleIpBondStatus(cinatra::request &req, cinatra::response &res) {
    json rJs;
    if (req.get_method() == "GET") {//获取ip bond 状态
        string result = Exec::Run("ip r s | grep default");
        if (result.find("bond") != string::npos) {
            rJs["switch"] = 1;
        } else {
            rJs["switch"] = 0;
        }
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Seccessed";
        res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
        return;
    }

    //设置ip bond开启或关闭
    int req_sw = 0;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    try {
        js.at("switch").get_to(req_sw);
    } catch (const std::exception& e) {

    }
    auto tv = req.body();
    string temp = string(tv.begin(), tv.end());

    int cur_sw = Exec::Run("ip r s | grep default").find("bond") != string::npos ? 1 : 0;
    if (req_sw == cur_sw) {
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Seccessed";
        res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
        return;
    }

    auto checkFile = [&](const string& srcPath, const string& dstPath) {
        if (access(dstPath.c_str(), F_OK) != 0) {
            auto fs = cmrc::misc::get_filesystem();
            auto cfgMisc = fs.open(srcPath.c_str());
            int fd = open(dstPath.c_str(), O_RDWR | O_CREAT, 0660);
            if (fd >= 0) {
                int r = write(fd, cfgMisc.cbegin(), cfgMisc.size());
                close(fd);
            }
        }
    };

    if (req_sw == 1) {//切换到bond
        checkFile("script/S30bond", "/etc/init.d/S30bond");
        Exec::Run("chmod +x /etc/init.d/S30bond");

        checkFile("script/interfaces_bond", "/etc/network/interfaces_bond");
        Exec::Run("ln -sf /etc/network/interfaces_bond /etc/network/interfaces");
    } else if (req_sw == 0) {//切换到normal
        Exec::Run("rm -rf /etc/init.d/S30bond");
        Exec::Run("rm -rf /etc/network/interfaces_normal");
        checkFile("script/interfaces_normal", "/etc/network/interfaces_normal");
        Exec::Run("ln -sf /etc/network/interfaces_normal /etc/network/interfaces");
    } else {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed";
        res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
        return;
    }

    //等待超时再重启
    auto rebootHandler = [&]() {
        std::this_thread::sleep_for(std::chrono::seconds(2));  // 等待2s，足够回复resp给网页的时间
        system("reboot");
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.detach();

    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";
    res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
}

void handleIpBond(cinatra::request &req, cinatra::response &res) {
    json rJs;
    if (req.get_method() == "GET") {
        json data;
        json ethJs;

        ethJs["name"] = "bond0";
        ethJs["ip"] = Network::GetIpByName("bond0");
        ethJs["mask"] = Network::GetMaskByName("bond0");
        ethJs["gateway"] = Network::GetGatewayName("bond0");
        ethJs["mac"] = Network::GetMacByName("bond0");
        data.push_back(ethJs);

        rJs["data"] = data;
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Seccessed";
        res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
        return;
    } else {
        auto sv = req.body();
        string bodyStr = string(sv.begin(), sv.end());
        json body = nlohmann::json::parse(bodyStr.c_str());
        try {
            string sInterfaceId = "bond0";
            string address = body["ip"];
            string netmask = body["mask"];
            string gateway = body["gateway"];
            if (Network::SetNetwork(sInterfaceId, address, netmask, gateway)) {
                rJs["error_code"] = "00";
                rJs["error_msg"] = "Seccessed";
                res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
                return;
            }
        } catch (const std::exception &e) {
        }

        rJs["error_code"] = "99";
        rJs["error_msg"] = "Failed";
        res.set_status_and_content(cinatra::status_type::ok, rJs.dump(), cinatra::req_content_type::json);
    }
}

void InitHttpIpBond(std::shared_ptr <cinatra::http_server> server) {
    server->set_http_handler<cinatra::GET, cinatra::PUT>("/api/v1/network/ipbonding/status", handleIpBondStatus);
    server->set_http_handler<cinatra::GET, cinatra::PUT>("/api/v1/network/ipbonding", handleIpBond);
}
