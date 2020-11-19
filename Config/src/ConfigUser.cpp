
#include <XAssets/Config/ConfigUser.h>
#include <XAssets/Util/Exec.h>

#include <fstream>
namespace xassets {

namespace config {

ConfigUser::ConfigUser() {
  PeelFile("user.yaml");
  fullPath = CurrentDir() + "/config/user.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigUser::~ConfigUser() {}

ConfigUser& ConfigUser::GetInstance() {
  static ConfigUser cfgUsr;
  return cfgUsr;
}
bool ConfigUser::UserChangePassword(string& usrName, string& oldPassword,
                                    string& newPassword) {
  if (auto ndUsers = nodeYml["users"]) {
    for (auto user : ndUsers) {
      int id = user["id"].as<int>();
      if (id <= 0) {
        continue;
      }
      string name = user["name"].as<string>();
      if (name != usrName) {
        continue;
      }

      string md5 = user["psmd5"].as<string>();
      if (oldPassword != md5) {
        break;
      }
      user["psmd5"] = newPassword;//xassets::util::Exec::Run("echo -n '" + newPassword + ".xbro' | md5sum | cut -d ' ' -f1");
      FileChange();
      Save();
      return true;
    }
  }
  return false;
}

bool ConfigUser::UserCheck(string& usrName, string& psmd5) {
  if (auto ndUsers = nodeYml["users"]) {
    for (auto user : ndUsers) {
      int id = user["id"].as<int>();
      if (id <= 0) {
        continue;
      }
      string name = user["name"].as<string>();
      if (name != usrName) {
        continue;
      }

      string md5 = user["psmd5"].as<string>();
      if (psmd5 != md5) {
        break;
      }
      return true;
    }
  }
  return false;
}
}  // namespace config
}  // namespace xassets
