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
            //获取时区
            static string GetIpByName(const string &network_name);
            static string GetMaskByName(const string &network_name);
            static string GetGatewayName(const string &network_name);
            static string GetMacByName(const string &network_name);
            static bool SetNetwork(const string &name, const string &ip, const string &mask, const string &gateway);
        };
    }  // namespace util
}  // namespace xassets