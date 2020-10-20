#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Web/NetManager/Network.h>

#include <cinatra/nlohmann_json.hpp>
#include <fstream>

using namespace nlohmann;
using namespace xassets::util;

void getNetwork(request& req, response& res) {
  json rJs;
  json data;
  bool bRet = false;
  do {
    if (access("/etc/network/interfaces", F_OK) != 0) {
      break;
    }

    string result = Exec::Run("cat /etc/network/interfaces");
    if (result.size() == 0) {
      break;
    }
    vector<string> vctResult = UtilString::splitString(result, "auto ");

    if (vctResult.size() < 2) {
      break;
    }
    for (auto& ethString : vctResult) {
      string sInterfaceId = "";
      string address = "";
      string netmask = "";
      string gateway = "";

      //非eth0 eth1的内容，不采用
      if (ethString.find("eth0") == string::npos &&
          ethString.find("eth1") == string::npos) {
        continue;
      }
      //分析每一行内容
      vector<string> vctEthString = UtilString::splitString(ethString, "\n");
      for (int idx = 0; idx < vctEthString.size(); idx++) {
        string tempString = vctEthString[idx];
        if (tempString.find("eth0") != string::npos) {
          sInterfaceId = "eth0";
        } else if (tempString.find("eth1") != string::npos) {
          sInterfaceId = "eth1";
        }

        //以下的判断，都是基于先判断是否存在#，再判断正常存在
        auto getParam = [&](const string& patten, string& result) {
          if (tempString.find("#" + patten + " ") != string::npos) {
            result = "";
          } else if (tempString.find(patten + " ") != string::npos) {
              vector tv = UtilString::splitString(tempString, patten + " ");
              if (tv.size()>0) {
                  result = tv[0];
              } else {
                  result = "";
              }
          }
        };

        getParam("address", address);
        getParam("netmask", netmask);
        getParam("gateway", gateway);
      }
      string sHwaddr = Exec::Run("ifconfig -a " + sInterfaceId + " | grep HWaddr | awk -F 'HWaddr ' '{print $2}'");
      auto pos = sHwaddr.find(" ");
      if (pos != 0 && pos != string::npos) {
          sHwaddr = sHwaddr.substr(0, pos);
      }

      json ethJs;
      ethJs["name"] = sInterfaceId;
      ethJs["mac"] = sHwaddr;
      ethJs["ip"] = address;
      ethJs["mask"] = netmask;
      ethJs["gateway"] = gateway;
      data.push_back(ethJs);
    }
    bRet = true;
    rJs["data"] = data;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Seccessed";
  } while (false);
  if (!bRet) {
    rJs["error_code"] = "99";
    rJs["error_msg"] = "Failed";
  }
  res.set_status_and_content(status_type::ok, rJs.dump(),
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
