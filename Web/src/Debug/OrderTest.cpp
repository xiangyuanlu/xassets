//
// Created by wuzhixi on 2020/10/23.
//
#include <XAssets/Web/Debug/OrderTest.h>
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/StripTest.h>
#include <XAssets/Util/UtilString.h>
#include <cinatra/nlohmann_json.hpp>
#include <XAssets/Web/UserLog.h>

using namespace xassets::biz;
using namespace xassets::util;
using namespace nlohmann;

string getStringParam(request& req, const string& name) {
    string value = "";
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    if (bodyStr.size() > 0) {
        json js = json::parse(bodyStr.c_str());
        try {
            json::value_t type = js.at(name).type();
            switch (type) {
                case json::value_t::string:
                    value = js.at(name).get<string>();
                    break;
                case json::value_t::number_integer:
                case json::value_t::number_unsigned:
                    value = to_string(js.at(name).get<int>());
                    break;
                case json::value_t::number_float:
                    value = to_string(js.at(name).get<float>());
                    break;
                default:
                    cout<<name<<" other type:"<<(int)type<<endl;
                    break;
            }
        } catch (const std::exception& e) {

        }
    } else {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return "";
        }
        value = string(param);
    }
    return value;
}

int getIntParam(request& req, const string& name) {
    int value = -1;
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    if (bodyStr.size() > 0) {
        json js = json::parse(bodyStr.c_str());
        try {
            json::value_t type = js.at(name).type();
            if (type == json::value_t::string) {
                value = atoi(js.at(name).get<string>().c_str());
            } else if (type == json::value_t::number_integer || type == json::value_t::number_unsigned) {
                value = js.at(name).get<int>();
            } else {
                cout<<name<<" other type:"<<(int)type<<endl;
            }
        } catch (const std::exception& e) {

        }
    } else {
        auto param = req.get_query_value(name);
        if (param.empty()) {
            return -1;
        }
        value = atoi(string(param).c_str());
    }
    return value;
}
void getPortParam(request& req, string& pPort, string& sPort, string& w_channel) {
    pPort = getStringParam(req, "primary_port");
    sPort = getStringParam(req, "standby_port");
    w_channel = getStringParam(req, "w_channel");
    return;
}

void setRetParam(response& res, int err) {
    json js;
    switch (err) {
        case 0:
            js["error_code"] = "00";
            js["error_msg"] = "Okay";
            break;
        case -1:
            js["error_code"] = "-1";
            js["error_msg"] = "未启动测试或主备端口不正确";
            break;
        case -2:
            js["error_code"] = "-2";
            js["error_msg"] = "通讯失败";
            break;
        case -3:
            js["error_code"] = "-3";
            js["error_msg"] = "已启动其他测试端口";
            break;
        case 99:
            js["error_code"] = "99";
            js["error_msg"] = "参数不足";
            break;
        default:
            break;
    }
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderStart(request& req, response& res) {
  json js;
  string pPort, sPort, w_channel;
  getPortParam(req, pPort, sPort, w_channel);
  if (pPort == "" && w_channel == "") {
    setRetParam(res, 99);
    return;
  }

  int iRet;
  if (pPort != "") {//有线指令测试启动
    iRet = StripTest::GetInstance().Start(pPort, sPort);
  } else {
    iRet = StripTest::GetInstance().Start(w_channel, "");
  }
  if (iRet == -1) {
    js["error_code"] = "-1";
    js["error_msg"] = "串口正在采集，需要停止采集后测试。";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
    return;
  }
  if (iRet == -2) {
    js["error_code"] = "-2";
    js["error_msg"] = "端口配对有误，无法组成主备端口";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
    return;
  }
  if (iRet == -3) {
    js["error_code"] = "-3";
    js["error_msg"] = "已启动其他测试端口";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
    return;
  }
  setRetParam(res, 0);
}

void handleOrderStop(request& req, response& res) {
    StripTest::GetInstance().Stop();
    setRetParam(res, 0);
}

void handleOrderAutoAddr(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }

    int iRet = StripTest::GetInstance().AutoAddress(pPort, sPort, addr);
    if (iRet < 0) {
        setRetParam(res, iRet);
        return;
    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderULen(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }
    if (pPort != "") {
        if (req.get_method() == method_name(GET)) {
            int iRet = StripTest::GetInstance().ReadULen(pPort, sPort, addr);
            if (iRet < 0) {
                setRetParam(res, iRet);
                return;
            }

            json data;
            data["u_len"] = iRet;
            js["data"] = data;
        } else {
            int u_len = getIntParam(req, "u_len");
            if (u_len <= 0 || u_len > 64) {
                setRetParam(res, 99);
                return;
            }
            int iRet = StripTest::GetInstance().SetULen(pPort, sPort, addr, u_len);
            if (iRet < 0) {
                setRetParam(res, iRet);
                return;
            }
        }
        js["error_code"] = "00";
        js["error_msg"] = "Okay";
    } else {
        js["error_code"] = "99";
        js["error_msg"] = "param error";
    }
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderESN(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }

    if (pPort != "") {//有线指令测试
        string esn = "";
        int iRet = StripTest::GetInstance().ReadESN(pPort, sPort, addr, esn);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        data["esn"] = esn;
        js["data"] = data;
    } else {

    }
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderInsMode(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        int iRet = StripTest::GetInstance().ReadInsMode(pPort, sPort, addr);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        if (iRet == 0xeeee) {
            data["install_mode"] = 0;
        } else if (iRet == 0x1111) {
            data["install_mode"] = 1;
        } else {
            setRetParam(res, -2);
            return;
        }
        js["data"] = data;
    } else {
        int ins_mode = getIntParam(req, "install_mode");
        if (ins_mode != 0 && ins_mode != 1) {
            setRetParam(res, 99);
            return;
        }
        int iRet = StripTest::GetInstance().SetInsMode(pPort, sPort, addr, ins_mode);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    }
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderETag(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    int u_pos = getIntParam(req, "u_pos");
    if ((pPort == "" && w_channel == "") || addr <= 0 || u_pos <= 0) {
        setRetParam(res, 99);
        return;
    }
    string id = "";
    int iRet = StripTest::GetInstance().ReadUTag(pPort, sPort, addr, u_pos, id);
    if (iRet < 0) {
        setRetParam(res, iRet);
        return;
    }
    json data;
    data["e_tag"] = id;

    js["data"] = data;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderLED(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    int u_pos = getIntParam(req, "u_pos");
    int blue = getIntParam(req, "blue");
    int red = getIntParam(req, "red");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }

    char buf[2] = {0};
    buf[1] = (red << 4) | blue;
    int iRet = StripTest::GetInstance().SetLed(pPort, sPort, addr, u_pos, buf);
    if (iRet < 0) {
        setRetParam(res, iRet);
        return;
    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderTopLED(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    string blue = getStringParam(req, "blue");
    string red = getStringParam(req, "red");
    string green = getStringParam(req, "green");
    if ((pPort == "" && w_channel == "") || addr <= 0) {
        setRetParam(res, 99);
        return;
    }
    string status = "0" + green + red + blue;
    char buf[2] = {0};
    UtilString::StringToHexIntArray(status, buf, 2);
    int iRet = StripTest::GetInstance().SetTopLed(pPort, sPort, addr, buf);
    if (iRet < 0) {
        setRetParam(res, iRet);
        return;
    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderReadTH(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    int type =  getIntParam(req, "type");
    if ((pPort == "" && w_channel == "") || addr <= 0 ) {
        setRetParam(res, 99);
        return;
    }

    vector<int> envVal;
    int iRet = StripTest::GetInstance().ReadTH(pPort, sPort, addr, envVal);
    if (iRet < 0 || envVal.size() < 12) {
        setRetParam(res, iRet);
        return;
    }

    auto envTxt = [&] (int val) {
        string str = "";
        if (val >= 0x7fff) return str;
        if (val == 0x7fee) return str = "Error";
        stringstream ss;
        ss << fixed << setprecision(2) << val * 0.01f;
        str =  ss.str();
        return str;
    };
    json data;
    if (type == 0) {
        data["inner_up"] = envTxt(envVal[0]);
        data["inner_mid"] = envTxt(envVal[1]);
        data["inner_down"] = envTxt(envVal[2]);
        data["out_up"] = envTxt(envVal[3]);
        data["out_mid"] = envTxt(envVal[4]);
        data["out_down"] = envTxt(envVal[5]);
    } else {
        data["inner_up"] = envTxt(envVal[6]);
        data["inner_mid"] = envTxt(envVal[7]);
        data["inner_down"] = envTxt(envVal[8]);
        data["out_up"] = envTxt(envVal[9]);
        data["out_mid"] = envTxt(envVal[10]);
        data["out_down"] = envTxt(envVal[11]);
    }

    js["data"] = data;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderCali(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    int addr = getIntParam(req, "addr");
    int type = getIntParam(req, "type");
    int pos = getIntParam(req, "pos");
    string vStr = getStringParam(req, "value");
    if ((pPort == "" && w_channel == "") || addr <= 0 || vStr == "") {
        setRetParam(res, 99);
        return;
    }

    float value;
    istringstream iss(vStr);
    iss >> value;

    int iRet = StripTest::GetInstance().Cali(pPort, sPort, addr, type, pos, value);
    if (iRet < 0) {
        setRetParam(res, iRet);
        return;
    }

    json data;
    data["value"] = value;

    js["data"] = data;
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderAddr(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    if ((pPort == "" && w_channel == "")) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        int addr = 0;
        int iRet = StripTest::GetInstance().ReadAddr(pPort, sPort, addr);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        data["addr"] = addr;

        js["data"] = data;
    } else {
        int addr_old = getIntParam(req, "addr_old");
        int addr_new = getIntParam(req, "addr_new");
        int iRet = StripTest::GetInstance().SetAddr(pPort, sPort, addr_old, addr_new);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    }
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}


void handleOrderStripInfo(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    if ((pPort == "" && w_channel == "")) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        int addr = getIntParam(req, "addr");
        int u_pos = getIntParam(req, "u_pos");
        int status = getIntParam(req, "status");
        //check param
        if ((addr <=0 || addr > 254) || u_pos > 64 || u_pos <= 0) {
            setRetParam(res, 99);
            return;
        }

        string info;
        int iRet = StripTest::GetInstance().ReadStripInfo(pPort, sPort, addr, u_pos, info, status);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        data["info"] = info;
        js["data"] = data;
    } else if (req.get_method() == method_name(POST)) {
        int addr = getIntParam(req, "addr");
        int u_pos = getIntParam(req, "u_pos");
        int u_len = getIntParam(req, "u_len");
        int bus_status = getIntParam(req, "bus_status");
        string e_tag = getStringParam(req, "e_tag");

        //check param
        if (e_tag.size() != 16 || (addr <=0 || addr > 254) || (u_pos + u_len > 64)) {
            setRetParam(res, 99);
            return;
        }
        int iRet = StripTest::GetInstance().SetStripInfo(pPort, sPort, addr, u_pos, e_tag, u_len, bus_status);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    } else {
        int addr = getIntParam(req, "addr");
        int u_pos = getIntParam(req, "u_pos");
        int u_len = getIntParam(req, "u_len");
        int bus_status = getIntParam(req, "bus_status");
        string e_tag = getStringParam(req, "e_tag");

        //check param
        if (e_tag.size() != 16 || (addr <=0 || addr > 254) || (u_pos + u_len > 64)) {
            setRetParam(res, 99);
            return;
        }
        int iRet = StripTest::GetInstance().SetUStripInfo(pPort, sPort, addr, u_pos, e_tag, u_len, bus_status);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderTagInfo(request& req, response& res) {
    json js;
    string pPort, sPort, w_channel;
    getPortParam(req, pPort, sPort, w_channel);
    if ((pPort == "" && w_channel == "")) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        int addr = getIntParam(req, "addr");
        int u_pos = getIntParam(req, "u_pos");
        //check param
        if ((addr <=0 || addr > 254) || u_pos > 64 || u_pos <= 0) {
            setRetParam(res, 99);
            return;
        }
        string info;
        int iRet = StripTest::GetInstance().ReadUserTag(pPort, sPort, addr, u_pos, info);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        data["info"] = info;
        js["data"] = data;
    } else {
        int addr = getIntParam(req, "addr");
        int u_pos = getIntParam(req, "u_pos");
        string info = getStringParam(req, "info");

        //check param
        if ((addr <=0 || addr > 254) || u_pos > 64 || u_pos <= 0 || info.size() <= 0) {
            setRetParam(res, 99);
            return;
        }
        int iRet = StripTest::GetInstance().SetUserTag(pPort, sPort, addr, u_pos, info);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    }
    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderDebug(request& req, response& res) {
  json js;
  string pPort, sPort, w_channel;
  getPortParam(req, pPort, sPort, w_channel);
  if (pPort == "") {
    setRetParam(res, 99);
    return;
  }

  int addr = getIntParam(req, "addr");
  int action = getIntParam(req, "action");
  //check param
  if (addr <=0 || addr > 254) {
    setRetParam(res, 99);
    return;
  }
  int iRet = StripTest::GetInstance().SetDebug(pPort, addr, action);
  if (iRet < 0) {
    setRetParam(res, iRet);
    return;
  }
  js["error_code"] = "00";
  js["error_msg"] = "Okay";
  res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderRackInfo(request& req, response& res) {
    json js;
    int addr = -1;

    auto addr_req = req.get_query_value("addr");
    if(!addr_req.empty()) {
        addr = std::stoi(string(addr_req));
    }
    
    string pPort = string( req.get_query_value("p_port"));
    string sPort = string( req.get_query_value("s_port"));
    //0 设置    1 恢复出厂
    int factory_restore = -1;
    auto f_r_str = req.get_query_value("factory_restore");
    if(!f_r_str.empty()) {
        factory_restore = std::stoi(string(f_r_str));
    }

    if (addr <=0 || addr > 254 || "" == pPort) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        //先读esn,结果要携带esn,更方便定位
        string esn ="";
        int iRet = StripTest::GetInstance().ReadESN  (pPort, sPort, addr,  esn);
        if (iRet < 0 || esn.empty()) {
            setRetParam(res, iRet);
            return;
        }

        string info;
        // param 65 to get all, param -1 to get rack info but realtime
        iRet = StripTest::GetInstance().ReadStripInfo(pPort, sPort, addr, 65, info, -1);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        data["info"] = json::parse(info);
        data["esn"] = esn;
        js["data"] = data;
    } else if (req.get_method() == method_name(POST)) {
        json info;
        //设置,需要解析body,出厂设置无需提供taglist

        auto body = req.body();
        if(!body.empty()) {
            string bodyStr = string(body.begin(), body.end());
            json js = json::parse(bodyStr.c_str());
            info = js["data"]["info"];
        }

        int iRet = StripTest::GetInstance().SetRackInfo(pPort, sPort, addr,info );
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
    } else {

    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void handleOrderLedRules(request& req, response& res) {
    json js;
    int addr = -1;

    auto addr_req = req.get_query_value("addr");
    if(!addr_req.empty()) {
        addr = std::stoi(string(addr_req));
    }
    
    string pPort = string( req.get_query_value("p_port"));
    string sPort = string( req.get_query_value("s_port"));

    if (addr <=0 || addr > 254 || "" == pPort) {
        setRetParam(res, 99);
        return;
    }

    if (req.get_method() == method_name(GET)) {
        string info;
        // param 65 to get all, param -1 to get rack info but realtime
        int iRet = StripTest::GetInstance().ReadLedRules (pPort, sPort, addr, info);
        if (iRet < 0) {
            setRetParam(res, iRet);
            return;
        }
        json data;
        // data["info"] = json::parse(info);
        js["data"] = json::parse(info);
    } else if (req.get_method() == method_name(POST)) {
        //必须设置正确的mode
        auto body = req.body();
        json info ;
        if(!body.empty()) {
            string bodyStr = string(body.begin(), body.end());
            json js = json::parse(bodyStr.c_str());
            info = js["data"];
        }
        string info_str = info.dump();
        int iRet = StripTest::GetInstance().WriteLedRules(pPort, sPort, addr,info_str );
        if (iRet < 0 || 99 == iRet) {
            setRetParam(res, iRet);
            return;
        }
    } else {

    }

    js["error_code"] = "00";
    js["error_msg"] = "Okay";
    res.set_status_and_content(status_type::ok, js.dump(), req_content_type::json);
}

void InitHttpOrderTest(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<POST>("/api/v1/order/start", handleOrderStart, check_m{}, log_m{});
    server->set_http_handler<POST>("/api/v1/order/stop", handleOrderStop, check_m{}, log_m{});
    server->set_http_handler<POST>("/api/v1/order/auto_addr", handleOrderAutoAddr, check_m{}, log_m{});
    server->set_http_handler<GET, POST>("/api/v1/order/u_len", handleOrderULen, check_m{}, log_m{});
    server->set_http_handler<GET>("/api/v1/order/esn", handleOrderESN);
    server->set_http_handler<GET, POST>("/api/v1/order/install_mode", handleOrderInsMode, check_m{}, log_m{});
    server->set_http_handler<GET>("/api/v1/order/e_tag", handleOrderETag);
    server->set_http_handler<POST>("/api/v1/order/led", handleOrderLED, check_m{}, log_m{});
    server->set_http_handler<POST>("/api/v1/order/top_led", handleOrderTopLED, check_m{}, log_m{});
    server->set_http_handler<GET>("/api/v1/order/read", handleOrderReadTH);
    server->set_http_handler<POST>("/api/v1/order/cali", handleOrderCali, check_m{}, log_m{});
    server->set_http_handler<GET, POST>("/api/v1/order/addr", handleOrderAddr, check_m{}, log_m{});
    server->set_http_handler<GET, PUT, POST>("/api/v1/order/s_info", handleOrderStripInfo, check_m{}, log_m{});
    server->set_http_handler<GET, POST>("/api/v1/order/tag_info", handleOrderTagInfo, check_m{}, log_m{});
    server->set_http_handler<GET, POST>("/api/v1/order/debug", handleOrderDebug, check_m{}, log_m{});
    server->set_http_handler<GET, PUT, POST>("/api/v1/order/rack_info", handleOrderRackInfo, check_m{}, log_m{});
    server->set_http_handler<GET, PUT, POST>("/api/v1/order/led_rules", handleOrderLedRules, check_m{}, log_m{});
}