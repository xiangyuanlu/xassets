
#include <XAssets/Config/ConfigUser.h>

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
      user["psmd5"] = newPassword;
      ofstream ofs(fullPath, ios::out | ios::trunc);
      if (ofs) {
        ofs << nodeYml;
        ofs.close();
      }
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

bool ConfigUser::NorthGet(string& usrName, string& passwortd) {
  if (auto north = nodeYml["north"]) {
    usrName = north["name"].as<string>();
    passwortd = north["password"].as<string>();
    return true;
  }
  return false;
}
bool ConfigUser::NorthChangePassword(string& passwortd) {
  nodeYml["north"]["password"] = passwortd;
  ofstream ofs(fullPath, ios::out | ios::trunc);
  if (ofs) {
    ofs << nodeYml;
    ofs.close();
  }
  return true;
}
bool ConfigUser::NorthCheck(string& usrName, string& psssword) {
  if (auto north = nodeYml["north"]) {
    if (north["name"].as<string>() != usrName ||
        north["password"].as<string>() != psssword) {
      return false;
    }
    return true;
  }
  return true;
}

}  // namespace config
}  // namespace xassets
