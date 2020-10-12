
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

}  // namespace config
}  // namespace xassets
