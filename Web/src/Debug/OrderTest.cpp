//
// Created by wuzhixi on 2020/10/23.
//
#include <XAssets/Web/Debug/OrderTest.h>
#include <XAssets/Biz/AssetsManager.h>

#include <cinatra/nlohmann_json.hpp>
using namespace xassets::biz;
using json = nlohmann::json;

void SetRetParam() {

}
void handleOrderStart(request& req, response& res) {
    json js;
    auto getParam = [&] (const string& name) {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return "";
        }
        return string(param);
    };
    string pPort = getParam("primary_port");
    string sPort = getParam("standby_port");
    string channel = getParam("w_channel");
    string devAddr = getParam("addr");

    if (pPort == "" && channel == "") {
        js["error_code"] = "99";
        js["error_msg"] = "参数不足";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }

    if (pPort != "") {//有线指令测试启动
        //检查端口是否被占用采集
        vector<shared_ptr<AssetStrip>> strips = AssetsManager::GetInstance().GetStrips(pPort, sPort, "true", devAddr);
        if (strips.size() > 0) {
            js["error_code"] = "99";
            js["error_msg"] = "串口正在采集，需要停止采集后测试。";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }

        auto channel =  AssetsManager::GetInstance().GetPairChannel(pPort, sPort);
        if (channel == nullptr) {
            js["error_code"] = "99";
            js["error_msg"] = "端口配对有误，无法组成主备端口";
        } else {
            js["error_code"] = "00";
            js["error_msg"] = "Seccessed";
        }
    } else {
        js["error_code"] = "00";
        js["error_msg"] = "Seccessed";
    }
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);

}

void handleOrderStop(request& req, response& res) {
    json js;
    auto getParam = [&] (const string& name) {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return "";
        }
        return string(param);
    };
    string pPort = getParam("primary_port");
    string sPort = getParam("standby_port");
    string channel = getParam("w_channel");

    if (pPort == "" && channel == "") {
        js["error_code"] = "99";
        js["error_msg"] = "参数不足";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }

    if (pPort != "") {//有线指令测试停止
        AssetsManager::GetInstance().DelPairChannel(pPort, sPort);
    } else {

    }
    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);

}

void handleOrderAutoAddr(request& req, response& res) {
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderULen(request& req, response& res) {
    json js;
    auto getParam = [&] (const string& name) {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return "";
        }
        return string(param);
    };
    string pPort = getParam("primary_port");
    string sPort = getParam("standby_port");
    string channel = getParam("w_channel");
    string addr = getParam("addr");
    if ((pPort == "" && channel == "") || addr == "") {
        js["error_code"] = "99";
        js["error_msg"] = "参数不足";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }

    if (pPort != "") {//有线指令测试
        //检查端口是否被占用采集
        vector <shared_ptr<AssetStrip>> strips = AssetsManager::GetInstance().GetStrips(pPort, sPort, "true", devAddr);
        if (strips.size() > 0) {
            js["error_code"] = "99";
            js["error_msg"] = "串口正在采集，需要停止采集后测试。";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }

        auto channel = AssetsManager::GetInstance().GetPairChannel(pPort, sPort);
        if (channel == nullptr) {
            js["error_code"] = "99";
            js["error_msg"] = "端口配对有误，无法组成主备端口";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }

        if (req.get_method() == method_name(GET)) {
            auto resp = channel->Query(attoi(addr.c_str()), ModbusReadBytes, 0x03, 1);
            if (resp == nullptr) {
                js["error_code"] = "99";
                js["error_msg"] = "读取U高失败";
                res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            }
            int UNum = resp->GetUint16(0);
            if (UNum > 64) {
                UNum = 64;
            }
            json data;
            data["u_len"] = UNum;
            js["data"] = data;
        } else {
            auto req = channel->SetAsync(attoi(addr.c_str()), 0x10, 0x03, 1, const_cast<char*>(buffer), len);
            if (req == nullptr || req->Wait(500) == nullptr) {
                js["error_code"] = "99";
                js["error_msg"] = "设置U高失败";
                res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            }
        }
    } else {

    }

    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderESN(request& req, response& res) {
    json js;
    auto getParam = [&] (const string& name) {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return "";
        }
        return string(param);
    };
    string pPort = getParam("primary_port");
    string sPort = getParam("standby_port");
    string channel = getParam("w_channel");
    string addr = getParam("addr");
    if ((pPort == "" && channel == "") || addr == "") {
        js["error_code"] = "99";
        js["error_msg"] = "参数不足";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }

    if (pPort != "") {//有线指令测试
        //检查端口是否被占用采集
        vector <shared_ptr<AssetStrip>> strips = AssetsManager::GetInstance().GetStrips(pPort, sPort, "true", devAddr);
        if (strips.size() > 0) {
            js["error_code"] = "99";
            js["error_msg"] = "串口正在采集，需要停止采集后测试。";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }

        auto channel = AssetsManager::GetInstance().GetPairChannel(pPort, sPort);
        if (channel == nullptr) {
            js["error_code"] = "99";
            js["error_msg"] = "端口配对有误，无法组成主备端口";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }
        auto resp = pc->Query(addr, ModbusReadBytes, 0x200, 10);
        if (resp == nullptr) {
            js["error_code"] = "99";
            js["error_msg"] = "查询ESN失败";
            res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
            return;
        }
        string esn = resp->GetString();

    } else {

    }
    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}
void InitHttpOrderTest(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<POST>("/api/v1/order/start", handleOrderStart);
    server->set_http_handler<POST>("/api/v1/order/stop", handleOrderStop);
    server->set_http_handler<POST>("/api/v1/order/auto_addr", handleOrderAutoAddr);
    server->set_http_handler<GET, POST>("/api/v1/order/u_len", handleOrderULen);
    server->set_http_handler<GET, POST>("/api/v1/order/u_len", handleOrderESN);
}