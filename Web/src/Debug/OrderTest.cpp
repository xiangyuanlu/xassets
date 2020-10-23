//
// Created by wuzhixi on 2020/10/23.
//
#include <XAssets/Web/Debug/OrderTest.h>
#include <XAssets/Biz/AssetsManager.h>

#include <cinatra/nlohmann_json.hpp>
using namespace xassets::biz;
using json = nlohmann::json;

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

    auto strips = AssetsManager::GetInstance().GetStrips(pPort, sPort, "true", devAddr);
    if (strips.size() > 0) {
        js["error_code"] = "99";
        js["error_msg"] = "串口正在采集，需要停止采集后测试。";
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
        return;
    }
    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderStop(request& req, response& res) {
    json js;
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

void handleOrderAutoAddr(request& req, response& res) {
    if (req.get_method() == "GET") {
        nlohmann::json js;
        res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
    } else {
        res.set_status_and_content(status_type::ok, "hello world");
    }
    json js;
    js["error_code"] = "00";
    js["error_msg"] = "Seccessed";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}
void InitHttpOrderTest(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<POST>("/api/v1/order/start", handleOrderStart);
    server->set_http_handler<POST>("/api/v1/order/stop", handleOrderStop);
    server->set_http_handler<POST>("/api/v1/order/auto_addr", handleOrderAutoAddr);
    server->set_http_handler<GET, POST>("/api/v1/order/u_len", handleOrderULen);
}