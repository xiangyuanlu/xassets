
#include <XAssets/Config/ConfigUser.h>

namespace xassets {

namespace config {

ConfigUser::ConfigUser() {
  PeelFile("user.yaml");
  string fullPath = CurrentDir() + "/config/user.yaml";
  nodeYml = YAML::LoadFile(fullPath);
}
ConfigUser::~ConfigUser() {}

ConfigUser& ConfigUser::GetInstance() {
  static ConfigUser cfgUsr;
  return cfgUsr;
}

void ConfigUser::Save() {}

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
    return false;
  }
}

}  // namespace config
}  // namespace xassets
