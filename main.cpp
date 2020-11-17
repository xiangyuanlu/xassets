
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Web/WebAPI.h>
#include <breakpad/client/linux/handler/exception_handler.h>
#include <fcntl.h>
#include <getopt.h>
#include <gflags/gflags.h>
#include <spdlog/spdlog.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include <iostream>
#include <thread>

#include "Version/version.h"
#include "spdlog/sinks/rotating_file_sink.h"

using namespace std;
using namespace xassets::web;
using namespace xassets::config;
using namespace xassets::biz;
using namespace xassets::util;
using namespace xassets::north;

int lockfd = -1;
// 写完minidump后的回调函数
static bool dumpCallback(const google_breakpad::MinidumpDescriptor& descriptor,
                         void* context, bool succeeded) {
  printf("Dump path: %s\n", descriptor.path());
  if (lockfd > 0) {
    ::close(lockfd);
  }
  // if (fork() == 0) {
  //   // setsid();
  //   execlp("/xbrother/app/xassets", "/xbrother/app/xassets", NULL);
  // }
  return succeeded;
}

DEFINE_bool(git, false, "show git version");
DEFINE_bool(sn, false, "show SN info");
DEFINE_bool(mac, false, "show MAC info");
DEFINE_int32(wait, 0, "wait for xx millisecond");

int main(int argc, char** argv) {
  google::SetUsageMessage("xassets");
  google::SetVersionString(tag_name);

  google::ParseCommandLineFlags(&argc, &argv, true);

  if (FLAGS_git) {
    printf("git %s:%s:%s\n", branch_name.c_str(), commit_hash.c_str(),
           tag_name.c_str());
    return 0;
  }
  if (FLAGS_sn) {
    string sn;
    HwAgent::GetInstance().GetSN(sn);
    printf("SN-%s\n", sn.c_str());
    return 0;
  }
  if (FLAGS_mac) {
    auto mac1 = HwAgent::GetInstance().GetMAC(0);
    auto mac2 = HwAgent::GetInstance().GetMAC(1);
    printf("MAC-%s,%s\n", mac1.c_str(), mac2.c_str());
    return 0;
  }
  if (FLAGS_wait > 0) {
    std::this_thread::sleep_for(FLAGS_wait * 1ms);
  }
  // file lock
  const char* lockName = "/var/lock/xassets.lock";
  lockfd = open(lockName, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (-1 == lockfd) {
    fprintf(stderr, "Error opening lock file %s\n", lockName);
    return EXIT_FAILURE;
  }

  if (flock(lockfd, LOCK_EX | LOCK_NB) != 0) {
    fprintf(stderr, "Error locking file %s\n", lockName);
    ::close(lockfd);
    return EXIT_FAILURE;
  }

  for (;;) {
    pid_t pid = fork();
    if (pid == 0) {
      ConfigGlobal& confGbl = ConfigGlobal::GetInstance();

      // 初始化ExceptionHandler
      google_breakpad::MinidumpDescriptor descriptor(
          confGbl.GetDumpPath());  // minidump文件写入到的目录
      google_breakpad::ExceptionHandler eh(descriptor, NULL, dumpCallback, NULL,
                                           true, -1);

      auto max_size = confGbl.GetLogSize();
      auto max_files = confGbl.GetLogFileNum();
      auto log_level = confGbl.GetLogLevel();
      auto logger = spdlog::rotating_logger_mt(
          "xassets", confGbl.GetLogDir() + "/xassets.log", max_size, max_files);
      spdlog::set_default_logger(logger);
      logger->set_pattern("[%m-%d %H:%M:%S.%e][%s:%#][%L] : %v");
      spdlog::set_level(static_cast<spdlog::level::level_enum>(log_level));
      spdlog::flush_on(static_cast<spdlog::level::level_enum>(log_level));

      SPDLOG_INFO("system start");

      auto& web = WebAPI::GetInstance();
      auto& assets = AssetsManager::GetInstance();
      auto& north = NorthManager::GetInstance();
      for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
      }
    } else {
      std::string fileName = "/proc/" + std::to_string(pid) + "/status";
      char line[256];
      for (;;) {
        sleep(3);
        std::ifstream fs(fileName);
        if (fs.is_open()) {
          int state = 0;
          while (fs.getline(line, 256)) {
            if (!memcmp(line, "State:", 6)) {
              if (line[7] == 'Z') {
                state = 1;
              }
              break;
            }
          }
          if (state == 0) continue;
        }

        break;
      }
      continue;
    }
  }
}
