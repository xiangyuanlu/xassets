
#include <XAssets/Config/ConfigWhiteList.h>
#include <string.h>

#include <fstream>
unsigned long getIpInt(string &strIp) {
  char tempIp[20];
  memset(tempIp, 0, 20);
  memcpy(tempIp, strIp.c_str(), strIp.size());
  char *next_token = NULL;
  char *ch1 = strtok_r(tempIp, ".", &next_token);
  char *ch2 = strtok_r(nullptr, ".", &next_token);
  char *ch3 = strtok_r(nullptr, ".", &next_token);
  char *ch4 = strtok_r(nullptr, ".", &next_token);
  if (ch1 == nullptr || ch2 == nullptr || ch3 == nullptr || ch4 == nullptr) {
    return 0;
  }
  unsigned int a = stoi(ch1);
  unsigned int b = stoi(ch2);
  unsigned int c = stoi(ch3);
  unsigned int d = stoi(ch4);
  return a * 256 * 256 * 256 + b * 256 * 256 + c * 256 + d;
}

namespace xassets {

namespace config {

ConfigWhiteList::ConfigWhiteList() {
  PeelFile("whitelist.yaml");
  fullPath = CurrentDir() + "/config/whitelist.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigWhiteList::~ConfigWhiteList() {}

ConfigWhiteList &ConfigWhiteList::GetInstance() {
  static ConfigWhiteList cfgUsr;
  return cfgUsr;
}

bool ConfigWhiteList::AddWhiteList(string &new_start_ip, string &new_end_ip,
                                   string &old_start_ip, string &old_end_ip) {
  unsigned long lBegin = getIpInt(new_start_ip);
  unsigned long lEnd = getIpInt(new_end_ip);
  if (new_end_ip.length() > 0) {
    if (lBegin > lEnd) {
      return false;
    }
  }

  YAML::Node IPlist;
  bool isFind = false;

  if (nodeYml["whitelist"]) {
    IPlist = nodeYml["whitelist"];
    for (auto ipNode : IPlist) {
      string start_ip = ipNode["start_ip"].as<string>();
      string end_ip = ipNode["end_ip"].as<string>();

      if (start_ip == old_start_ip && end_ip == old_end_ip) {
        ipNode["start_ip"] = new_start_ip;
        ipNode["end_ip"] = new_end_ip;
        isFind = true;
      } else {  // check is repeat
        unsigned long b_ip = getIpInt(start_ip);
        unsigned long e_ip = getIpInt(end_ip);
        if (lBegin == b_ip || (lBegin > b_ip && lBegin <= e_ip) ||
            (lBegin < b_ip && lEnd > b_ip)) {
          return false;
        }
      }
    }
  }
  if (!isFind) {
    YAML::Node ipNode;
    ipNode["start_ip"] = new_start_ip;
    ipNode["end_ip"] = new_end_ip;
    ipNode.SetStyle(YAML::EmitterStyle::Flow);
    IPlist.push_back(ipNode);
  }
  nodeYml["whitelist"] = IPlist;
  Save();
  // std::ofstream ofs(fullPath.c_str(), ios::out | ios::trunc);
  // if (ofs) {
  //   ofs << nodeYml;
  //   ofs.close();
  // }
  return true;
}

list<std::pair<string, string>> ConfigWhiteList::GetWhiteList() {
  list<std::pair<string, string>> whiteList;
  if (auto ndIPlist = nodeYml["whitelist"]) {
    for (auto white : ndIPlist) {
      std::pair<string, string> ip;
      ip.first = white["start_ip"].as<string>();
      ip.second = white["end_ip"].as<string>();
      whiteList.push_back(ip);
    }
  }
  return whiteList;
}

bool ConfigWhiteList::DelWhiteList(string &start_ip, string &end_ip) {
  if (auto tempList = nodeYml["whitelist"]) {
    YAML::Node IPList;
    for (auto ipNode : tempList) {
      string s_ip = ipNode["start_ip"].as<string>();
      string e_ip = ipNode["end_ip"].as<string>();
      if (start_ip == s_ip && end_ip == e_ip) {
        continue;
      }
      IPList.push_back(ipNode);
    }
    nodeYml["whitelist"] = IPList;
    std::ofstream ofs(fullPath.c_str(), ios::out | ios::trunc);
    if (ofs) {
      ofs << nodeYml;
      ofs.close();
    }
    return true;
  }
  return false;
}

bool ConfigWhiteList::WhiteListCheck(string &ip) {
  if (auto ndIPlist = nodeYml["whitelist"]) {
    for (auto white : ndIPlist) {
      string start_ip = white["start_ip"].as<string>();
      string end_ip = white["end_ip"].as<string>();

      if (end_ip == "") {
        end_ip = start_ip;
      }

      unsigned long lDesIp = getIpInt(ip);
      unsigned long lBegin = getIpInt(start_ip);
      unsigned long lEnd = getIpInt(end_ip);
      if ((lDesIp >= lBegin) && (lDesIp <= lEnd)) {
        return true;
      }
    }
    return false;
  }
  return true;
}

}  // namespace config
}  // namespace xassets
