#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Web/NetManager/Network.h>
#include <XAssets/Util/Network.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>

using namespace nlohmann;
using namespace xassets::util;

void getNetwork(request &req, response &res) {
    json rJs;
    json data;
    bool bRet = false;
    auto GetNetConfig = [&](const string &name) {
        json ethJs;
        ethJs["name"] = name;
        string ip = Network::GetIpByName(name.c_str());
        if (ip == "") {
            return;
        }
        ethJs["ip"] = ip;
        ethJs["mask"] = Network::GetMaskByName(name.c_str());
        ethJs["gateway"] = Network::GetGatewayName(name.c_str());
        ethJs["mac"] = Network::GetMacByName(name.c_str());
        data.push_back(ethJs);
    };
    GetNetConfig("eth0");
    GetNetConfig("eth1");
    rJs["data"] = data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void setNetwork(request &req, response &res) {
    json rJs;
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body = nlohmann::json::parse(bodyStr.c_str());
    try {
        string sInterfaceId = body["name"];
        string address = body["ip"];
        string netmask = body["mask"];
        string gateway = body["gateway"];
        if (sInterfaceId == "eth0" || sInterfaceId == "eth1") {
            if (Network::SetNetwork(sInterfaceId, address, netmask, gateway)) {
                rJs["error_code"] = "00";
                rJs["error_msg"] = "Seccessed";
                res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
                return;
            }
        }
    } catch (const std::exception &e) {
    }

    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void handleNetwork(request &req, response &res) {
    if (req.get_method() == "GET") {
        getNetwork(req, res);
    } else {
        setNetwork(req, res);
    }
}

void InitHttpNetwork(std::shared_ptr <cinatra::http_server> server) {
    server->set_http_handler<GET, PUT, POST>("/api/v1/network/lan",
                                             handleNetwork);
}
