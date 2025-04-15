#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Config/ConfigGpio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>
#include <iostream>

CMRC_DECLARE(yaml);
CMRC_DECLARE(misc);
namespace xassets {
namespace config {

ConfigGlobal::ConfigGlobal() {
  if (0 == access("/dev/i2c-5", F_OK)) {
    PeelFile("global_c02pro.yaml");
    fullPath = CurrentDir() + "/config/global_c02pro.yaml";
  } else {
    PeelFile("global.yaml");
    fullPath = CurrentDir() + "/config/global.yaml";
  }

  nodeYml = YAML::LoadFile(fullPath);

  do {
#ifdef RAINBOW_C  //在彩虹C上不修改/etc/init.d/的文件
    break;
#endif
    // for C02-PRO
    if (access("/dev/i2c-5", F_OK) == 0) {
      break;
    }

#ifdef __arm__
    if (access("/etc/init.d/S68xassets", F_OK) != 0) {
      auto fs = cmrc::misc::get_filesystem();
      auto cfgXassets = fs.open("misc/S68xassets");
      int fd = open("/etc/init.d/S68xassets", O_RDWR | O_CREAT, 0755);
      if (fd >= 0) {
        int r = write(fd, cfgXassets.cbegin(), cfgXassets.size());
        close(fd);
        system("sync");
      }
    }
    if (access("/etc/init.d/S05watchdog.sh", F_OK) != 0) {
      auto fs = cmrc::misc::get_filesystem();
      auto cfgXassets = fs.open("misc/S05watchdog.sh");
      int fd = open("/etc/init.d/S05watchdog.sh", O_RDWR | O_CREAT, 0755);
      if (fd >= 0) {
        int r = write(fd, cfgXassets.cbegin(), cfgXassets.size());
        close(fd);
        system("sync");
      }
    }
#endif
  } while (0);

  auto& cfgIO = ConfigGpio::GetInstance();
}
ConfigGlobal::~ConfigGlobal() {}
ConfigGlobal& ConfigGlobal::GetInstance() {
  static ConfigGlobal cfgSys;
  return cfgSys;
}

string ConfigGlobal::GetWebPort() {
  auto itm = nodeYml["web"]["port"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}
int ConfigGlobal::GetLogLevel() {
  auto itm = nodeYml["log"]["level"];
  if (!itm.IsDefined()) {
    return 6;
  }
  return itm.as<int>();
}
int ConfigGlobal::GetLogFileNum() {
  auto itm = nodeYml["log"]["file_num"];
  if (!itm.IsDefined()) {
    return 10;
  }
  return itm.as<int>();
}

int ConfigGlobal::GetLogSize() {
  auto itm = nodeYml["log"]["file_size"];
  if (!itm.IsDefined()) {
    return 1024 * 1024;
  }
  return itm.as<int>();
}
string ConfigGlobal::GetLogDir() {
  auto itm = nodeYml["log"]["path"];
  if (!itm.IsDefined()) {
    return CurrentDir() + "/log";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetWebIP() {
  auto itm = nodeYml["web"]["ip"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetWWWPath() {
  auto fullPath = CurrentDirExec() + "/www";
  return fullPath;
}
string ConfigGlobal::GetUploadPath() {
  auto itm = nodeYml["web"]["upload_path"];

  if (!itm.IsDefined()) {
    return "/xbrother/data/upload";
  }
  return itm.as<string>();
}

string ConfigGlobal::GetDumpPath() {
  auto itm = nodeYml["breakpad"]["dump_path"];

  if (!itm.IsDefined()) {
    return "/xbrother/data/dump";
  }
  return itm.as<string>();
}

int ConfigGlobal::GetMode() {
  auto itm = nodeYml["mode"];
  if (!itm.IsDefined()) {
    return 0;
  }
  return itm.as<int>();
}

bool ConfigGlobal::SetMode(int mode) {
  nodeYml["mode"] = mode;
  FileChange();
  Save();
  return true;
}

int ConfigGlobal::GetThresHumi() {
  auto itm = nodeYml["threshold"]["humi"];
  if (!itm.IsDefined()) {
    return 300;
  }
  return itm.as<int>();
}
int ConfigGlobal::GetThresTempe() {
  auto itm = nodeYml["threshold"]["tempe"];
  if (!itm.IsDefined()) {
    return 50;
  }
  return itm.as<int>();
}
int ConfigGlobal::GetPushAll() {
  auto itm = nodeYml["threshold"]["push_all"];
  if (!itm.IsDefined()) {
    return 300;
  }
  return itm.as<int>();
}

int ConfigGlobal::GetWtdMode() {
  auto itm = nodeYml["watchdog"]["mode"];
  if (!itm.IsDefined()) {
    return 3;
  }
  return itm.as<int>();
}

int ConfigGlobal::GetWtdPeriod() {
  auto itm = nodeYml["watchdog"]["period"];
  if (!itm.IsDefined()) {
    return 5;
  }
  return itm.as<int>();
}
string ConfigGlobal::GetWtdApp() {
  auto itm = nodeYml["watchdog"]["app"];
  if (!itm.IsDefined()) {
    return "";
  }
  return itm.as<string>();
}

}  // namespace config
}  // namespace xassets