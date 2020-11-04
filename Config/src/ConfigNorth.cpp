
#include <XAssets/Config/ConfigNorth.h>
#include <string.h>

#include <fstream>

#include <uuid/uuid.h>

string getUUID(){
    string guid;
    uuid_t uu;
    int i;
    uuid_generate(uu);

    char buf[3] = {0};
    for (i=0; i<16; i++) {
        sprintf(buf, "%02x", uu[i]);
        guid.append(buf, 2);
    }
    return guid;
}

namespace xassets {

    namespace config {

        ConfigNorth::ConfigNorth() {
            PeelFile("north.yaml");
            fullPath = CurrentDir() + "/config/north.yaml";
            nodeYml = YAML::LoadFile(fullPath);
        }
        ConfigNorth::~ConfigNorth() {}

        ConfigNorth &ConfigNorth::GetInstance() {
            static ConfigNorth cfgNorth;
            return cfgNorth;
        }

        void ConfigNorth::GetMqtt(string& ip, int& port, string& sys_name, string& sys_id) {
            auto pNode = nodeYml["Mqtt"][0];
            if (pNode) {
                ip = pNode["ip"].as<string>();
                sys_name = pNode["name"].as<string>();
                sys_id = pNode["id"].as<string>();
                if (sys_id == "") {
                    sys_id = getUUID();
                    pNode["id"] = sys_id;
                    FileChange();
                    Save();
                }
                port = pNode["port"].as<int>();
            }
        }

        void ConfigNorth::GetNextMqtt(int index, string& ip, int& port, string& sys_name, string& sys_id) {
            auto pNode = nodeYml["Mqtt"][index];
            if (pNode) {
                ip = pNode["ip"].as<string>();
                sys_name = pNode["name"].as<string>();
                sys_id = pNode["id"].as<string>();
                if (sys_id == "") {
                    sys_id = getUUID();
                    pNode["id"] = sys_id;
                    FileChange();
                    Save();
                }
                port = pNode["port"].as<int>();
            }
        }

        void ConfigNorth::GetHttp(string& user, string& password) {
            auto pNode = nodeYml["Http"][0];
            if (pNode) {
                user = pNode["user"].as<string>();
                password = pNode["psw"].as<string>();
            }
        }

        void ConfigNorth::ConfigNorth::GetSDK(string& ip, int& port) {
            auto pNode = nodeYml["SDK"][0];
            if (pNode) {
                ip = pNode["ip"].as<string>();
                port = pNode["port"].as<int>();
            }
        }

        bool ConfigNorth::SetMqtt(const string& ip, int port, const string& sys_name) {
            auto pNode = nodeYml["Mqtt"][0];
            if (pNode) {
                pNode["ip"] = ip;
                pNode["name"] = sys_name;
                pNode["port"] = port;
                FileChange();
                Save();
                return true;
            }
            return false;
        }

        bool ConfigNorth::SetHttp(const string& user, const string& password) {
            auto pNode = nodeYml["Http"][0];
            if (pNode) {
                pNode["user"] = user;
                pNode["psw"] = password;
                FileChange();
                Save();
                return true;
            }
            return false;
        }

        bool ConfigNorth::SetSDK(const string& ip, int port) {
            auto pNode = nodeYml["SDK"][0];
            if (pNode) {
                pNode["ip"] = ip;
                pNode["port"] = port;
                FileChange();
                Save();
                return true;
            }
            return false;
        }

        bool ConfigNorth::ConfigNorth::HttpAuth(const string& user, const string& password) {
            auto pNode = nodeYml["Http"][0];
            if (pNode) {
                string t_user = pNode["user"].as<string>();
                string t_password = pNode["psw"].as<string>();

                if (user == t_user && password == t_password) {
                    return true;
                }
                return false;
            }
            return true;
        }

    }  // namespace config
}  // namespace xassets
