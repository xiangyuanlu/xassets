
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Util/Network.h>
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
#include <linux/input.h>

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

void recovery() {
    struct input_event ev;
    int fd = open("/dev/input/event0", O_RDONLY);
    if (fd < 0) {
        return;
    }
    int isReboot = false;
    while (true) {
        memset(&ev, 0, sizeof(struct input_event));
        int ret = read(fd, &ev, sizeof(struct input_event));
        if (ret != sizeof(struct input_event)) {
            break;
        }

        if (ev.type != EV_KEY || ev.code != 57) {
            continue;
        }
        if (ev.value) {
            cout<<"recovery 1"<<endl;
            isReboot = true;
            auto rebootHandle = [&]() {
                int count = 0;
                while (isReboot) {
                    if (count < 5000) {
                        count += 10;
                        std::this_thread::sleep_for(std::chrono::milliseconds(10));
                        continue;
                    }
                    cout<<"recovery !!"<<endl;
                    Exec::Run("rm -rf /xbrother/app/config");
                    Network::ResetNetWork();
                    system("reboot");
                }
                cout<<"rebootHandle end"<<endl;
            };
            std::thread rbThread(rebootHandle);
            rbThread.detach();
        } else {
            cout<<"recovery 2"<<endl;
            isReboot = false;
        }
    }

}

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

  std::thread recoveryThread(recovery);
  recoveryThread.detach();
  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
