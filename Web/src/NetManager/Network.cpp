#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Web/NetManager/Network.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>

using namespace nlohmann;
using namespace xassets::util;

void getNetwork(request& req, response& res) {
  string ipJs = Exec::Run("ip -j addr");

  json jsIP = json::parse(ipJs);

  json jsResp;

  if (jsIP.size() > 0) {
    jsResp["error_code"] = "00";
    jsResp["error_msg"] = "Okay";

    json jsData;

    for (int i = 0; i < jsIP.size(); i++) {
      string linkType = jsIP[i]["link_type"];
      if (linkType == "ether") {
        json jsEth;
        string ifname = jsIP[i]["ifname"];
        jsEth["name"] = ifname;
        jsEth["mac"] = jsIP[i]["address"];
        if (jsIP[i]["addr_info"].size() > 0) {
          jsEth["ip"] = jsIP[i]["addr_info"][0]["local"];
          jsEth["mask"] = "255.255.255.0";
        }
        jsData.push_back(jsEth);
      }
    }

    jsResp["data"] = jsData;
  } else {
    jsResp["error_code"] = "99";
    jsResp["error_msg"] = "Failed";
  }
  res.set_status_and_content(status_type::ok, jsResp.dump(),
                             req_content_type::json);
}

void setNetwork(request& req, response& res) {
  json rJs;
  string sInterfaceId = "";
  string address = "";
  string netmask = "";
  string gateway = "";

  auto sv = req.body();
  string bodyStr = string(sv.begin(), sv.end());
  json body = nlohmann::json::parse(bodyStr.c_str());
  try {
    body.at("name").get_to(sInterfaceId);
    body.at("ip").get_to(address);
    body.at("mask").get_to(netmask);
    body.at("gateway").get_to(gateway);
  } catch (const std::exception& e) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  }

  if (sInterfaceId != "eth0" && sInterfaceId != "eth1") {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
    return;
  }

  Exec::Run("cp /etc/network/interfaces /tmp");
  string result = Exec::Run("cat /etc/network/interfaces");
  vector<string> vctResult = UtilString::splitString(result, "auto ");
  string newContent;
  for (int i = 0; i < vctResult.size(); i++) {
    string tempString = vctResult[i];
    //查找到对应的interface，并写入新的内容
    std::vector<string> vctSrc = UtilString::splitString(tempString, "\n");
    if (tempString.find(sInterfaceId) != string::npos) {
      string ethString = "auto " + sInterfaceId + "\n";
      ethString += "iface " + sInterfaceId + " inet static\n";

      if (address.size() == 0) {
        ethString += "#address\n";
      } else {
        ethString += "address " + address + "\n";
      }

      if (netmask.size() == 0) {
        ethString += "#netmask\n";
      } else {
        ethString += "netmask " + netmask + "\n";
      }

      if (gateway == "...") {  //网关为空
        ethString += "#gateway";
      } else {
        ethString += "gateway " + gateway;
      }

      newContent += ethString;
      if (i != (vctResult.size() - 1)) {
        newContent += "\n";
      }
    } else {  //将其他内容保留下来
      if (tempString.find("iface") !=
          string::npos) {  //网口属性的，都要加上auto前缀
        newContent += "auto " + tempString;
      } else {
        newContent += tempString;
      }
      if (i != (vctResult.size() - 1)) {
        newContent += "\n";
      }
      continue;
    }
  }

  // write new interface content to /etc/network/interfaces
  Exec::Run("echo \"" + newContent + "\" > /etc/network/interfaces");

  if (gateway != "...") {
    string cmd = "[ x`route -n | grep " + gateway +
                 "| awk '{print $1}'` != x ] || /sbin/route add default gw " +
                 gateway + " dev " + sInterfaceId;
    Exec::Run(cmd);
  }

  auto setnetworkHandler = [=]() {
    CTime::msleep(2000);  // 等待2000ms，足够回复resp给网页的时间
    Exec::Run("/bin/sh /xbrother/app/xtemplate/set_network.sh " + sInterfaceId);
  };
  std::thread rebootThread(setnetworkHandler);
  rebootThread.detach();

  res.set_status_and_content(status_type::ok, rJs.dump(),
                             req_content_type::json);
}

void handleNetwork(request& req, response& res) {
  if (req.get_method() == "GET") {
    getNetwork(req, res);
  } else {
    setNetwork(req, res);
  }
}

void InitHttpNetwork(std::shared_ptr<cinatra::http_server> server) {
  server->set_http_handler<GET, PUT, POST>("/api/v1/network/lan",
                                           handleNetwork);
}
