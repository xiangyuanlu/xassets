
#pragma once

#include <XAssets/Config/Config.h>

#include <list>
namespace xassets {

namespace config {

class ConfigWhiteList : public Config {
 public:
  static ConfigWhiteList &GetInstance();

 public:
  bool AddWhiteList(string &new_start_ip, string &new_end_ip,
                    string &old_start_ip, string &old_end_ip);
  list<std::pair<string, string>> GetWhiteList();
  bool DelWhiteList(string &start_ip, string &end_ip);
  bool WhiteListCheck(string &ip);

 private:
  std::string lastMatchIP = "";

 private:
  ConfigWhiteList();
  ~ConfigWhiteList();
  ConfigWhiteList(const ConfigWhiteList &) = delete;
  ConfigWhiteList &operator=(const ConfigWhiteList &) = delete;
};
}  // namespace config
}  // namespace xassets