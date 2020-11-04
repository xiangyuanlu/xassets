#pragma once

#include <XAssets/Config/Config.h>

#include <list>
namespace xassets {

    namespace config {

        class ConfigNorth : public Config {
        public:
            static ConfigNorth &GetInstance();

        public:
            void GetMqtt(string& ip, int& port, string& sys_name, string& sys_id);
            void GetNextMqtt(int index, string& ip, int& port, string& sys_name, string& sys_id);
            void GetHttp(string& user, string& password);
            void GetSDK(string& ip, int& port);

            bool SetMqtt(const string& ip, int port, const string& sys_name);
            bool SetHttp(const string& user, const string& password);
            bool SetSDK(const string& ip, int port);

            bool HttpAuth(const string& user, const string& password);

        private:
            ConfigNorth();
            ~ConfigNorth();
            ConfigNorth(const ConfigNorth &) = delete;
            ConfigNorth &operator=(const ConfigNorth &) = delete;
        };
    }  // namespace config
}  // namespace xassets