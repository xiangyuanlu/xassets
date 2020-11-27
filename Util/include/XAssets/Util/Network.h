//
// Created by wuzhixi on 2020/10/21.
//
#pragma once

#include <string>

using namespace std;
namespace xassets {

    namespace util {

        class Network {
        public:
            static void CheckFile(const string &network_name);
            static tuple<string, string, string, string> GetNetWorkByName1(const string &network_name);

            static string GetIpByName(const string &network_name);
            static string GetMaskByName(const string &network_name);
            static string GetGatewayName(const string &network_name);
            static string GetMacByName(const string &network_name);
            static int GetStatusByName(const string &network_name);
            static tuple<string, string, string, string> GetNetWorkByName(const string &network_name);
            static bool SetNetwork(const string &name, const string &ip, const string &mask, const string &gateway, int status);
            static int GetBondStatus();
            static bool SetBondStatus(int status);
            static void ResetNetWork();
        };
    }  // namespace util
}  // namespace xassets