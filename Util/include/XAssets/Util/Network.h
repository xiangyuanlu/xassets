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
            static tuple<string, string, string, string> GetNetWorkByName(const string &network_name);
            static bool SetNetwork(const string &name, const string &ip, const string &mask, const string &gateway, int status);
            static int GetBondStatus();
            static bool SetBondStatus(int status);
        };
    }  // namespace util
}  // namespace xassets