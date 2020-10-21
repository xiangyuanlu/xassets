#include <XAssets/Util/Network.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/Time.h>
#include <XAssets/Util/UtilString.h>
#include <cinatra/nlohmann_json.hpp>

#include <iostream>
#include <thread>
#include <sstream>

using namespace nlohmann;

namespace xassets {
    namespace util {
        string Network::GetIpByName(const string &network_name) {
            json ipInfo = json::parse(Exec::Run("ip -j addr"));
            if (!ipInfo.is_array()) {
                return "";
            }
            for (auto it : ipInfo) {
                if (!it.contains("ifname")) {
                    continue;
                }
                string name = it["ifname"];
                if (name.compare(network_name) != 0) {
                    continue;
                }

                if (!it.contains("addr_info") || !it["addr_info"].is_array() || it["addr_info"].size() == 0) {
                    continue;
                }
                return it["addr_info"][0]["local"].get<string>();
            }
            return "";
        }

        string Network::GetMaskByName(const string &network_name) {
            json ipInfo = json::parse(Exec::Run("ip -j addr"));
            if (!ipInfo.is_array()) {
                return "";
            }
            for (auto it : ipInfo) {
                if (!it.contains("ifname")) {
                    continue;
                }
                string name = it["ifname"];
                if (name.compare(network_name) != 0) {
                    continue;
                }
                if (!it.contains("addr_info") || !it["addr_info"].is_array() || it["addr_info"].size() == 0) {
                    continue;
                }
                unsigned int prefixlen = it["addr_info"][0]["prefixlen"];
                int mask = 0xffffffff << (32 - prefixlen);
                char temp[20] = {0};
                sprintf(temp, "%d.%d.%d.%d", (mask >> 24) & 0xff, (mask >> 16) & 0xff, (mask >> 8) & 0xff, mask & 0xff);

                return temp;
            }
            return "";
        }

        string Network::GetGatewayName(const string &network_name) {
            json ipInfo = json::parse(Exec::Run("ip -j route"));
            if (!ipInfo.is_array()) {
                return "";
            }
            for (auto it : ipInfo) {
                if (!it.contains("dev") || !it.contains("gateway")) {
                    continue;
                }

                string name = it["dev"];
                if (name.compare(network_name) != 0) {
                    continue;
                }

                return it["gateway"].get<string>();
            }
            return "";
        }

        string Network::GetMacByName(const string &network_name) {
            json ipInfo = json::parse(Exec::Run("ip -j addr"));
            if (!ipInfo.is_array()) {
                return "";
            }
            for (auto it : ipInfo) {
                if (!it.contains("ifname") || it["ifname"].get<string>().compare(network_name) != 0 || !it.contains("address")) {
                    continue;
                }
                return it["address"];
            }
            return "";
        }

        bool Network::SetNetwork(const string &name, const string &ip, const string &mask, const string &gateway) {
            string result =  Exec::Run("ifconfig " + name);
            if (result.find("Device not found") != string::npos) {
                return false;
            }

            string newContent = "";
            result = Exec::Run("cat /etc/network/interfaces");
            vector <string> vctResult = UtilString::splitString(result, "auto ");
            for (int i = 0; i < vctResult.size(); i++) {
                string tempString = vctResult[i];
                //查找到对应的interface，并写入新的内容
                std::vector <string> vctSrc = UtilString::splitString(tempString, "\n");
                if (tempString.find(name) != string::npos) {
                    string ethString = "auto " + name + "\n";
                    ethString += "iface " + name + " inet static\n";
                    ethString += "address " + ip + "\n";

                    if (mask.size() == 0) {
                        ethString += "#netmask\n";
                    } else {
                        ethString += "netmask " + mask + "\n";
                    }

                    if (gateway.size() == 0) {  //网关为空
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

            if (newContent.size() == 0) {
                return false;
            }
            // write new interface content to /etc/network/interfaces
            Exec::Run("echo \"" + newContent + "\" > /etc/network/interfaces");

            auto setnetworkHandler = [=](string t_name, string t_ip, string t_mask, string t_gw) {
                string cur_gw = GetGatewayName(t_name);
                CTime::msleep(2000);  // 等待2000ms，足够回复resp给网页的时间
                string cmd = "/sbin/ifconfig " + t_name + " " + t_ip + " netmask " + t_mask;
                Exec::Run(cmd);

                if (cur_gw.compare(t_gw.c_str()) != 0) {
                    cmd = "/sbin/route add default gw " + t_gw + " dev " + t_name;
                    Exec::Run(cmd);
                    cmd = "/sbin/route del default gw " + cur_gw;
                    Exec::Run(cmd);
                } else {
                    cmd = "[ x`/sbin/route -n | grep " + t_gw + " | awk '{print $1}'` != x ] || /sbin/route add default gw " + t_gw + " dev " + t_name;
                    Exec::Run(cmd);
                }
            };
            std::thread tThread(setnetworkHandler, name, ip, mask, gateway);
            tThread.detach();

            return true;
        }
    }  // namespace util
}  // namespace xassets