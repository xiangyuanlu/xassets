
#pragma once

#include <XAssets/Config/Config.h>

namespace xassets {

namespace config {

class ConfigUser : public Config {
 public:
  static ConfigUser& GetInstance();

 public:
  bool UserChangePassword(string& usrName, string& oldPassword,
                          string& newPassword);
  bool UserCheck(string& usrName, string& psmd5);

  bool NorthGet(string& usrName, string& passwortd);
  bool NorthChangePassword(string& passwortd);
  bool NorthCheck(string& usrName, string& psssword);

 private:
  ConfigUser();
  ~ConfigUser();
  ConfigUser(const ConfigUser&) = delete;
  ConfigUser& operator=(const ConfigUser&) = delete;
};
}  // namespace config
}  // namespace xassets