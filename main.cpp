#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Biz/ZigbeeManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/North/NorthManager.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Util/Network.h>
#include <XAssets/Web/WebAPI.h>
#include <breakpad/client/linux/handler/exception_handler.h>
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <gflags/gflags.h>
#include <linux/input.h>
#include <linux/watchdog.h>
#include <spdlog/spdlog.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/wait.h>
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
DEFINE_bool(watchdog, false, "wathdog mode");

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
      isReboot = true;
      auto rebootHandle = [&]() {
        int count = 0;
        while (isReboot) {
          if (count < 5000) {
            count += 10;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
          }
          Exec::Run("rm -rf /xbrother/app/config");
          Network::ResetNetWork();
          system("reboot");
        }
      };
      std::thread rbThread(rebootHandle);
      rbThread.detach();
    } else {
      isReboot = false;
    }
  }
}

int watchdog() {
  char line[1024 * 10];
  // file lock
  const char* lockName = "/var/lock/watchdog.lock";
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

  auto max_size = confGbl.GetLogSize();
  auto max_files = confGbl.GetLogFileNum();
  auto log_level = confGbl.GetLogLevel();
  auto logger = spdlog::rotating_logger_mt(
      "watchdog", confGbl.GetLogDir() + "/watchdog.log", max_size, max_files);
  spdlog::set_default_logger(logger);
  logger->set_pattern("[%m-%d %H:%M:%S.%e][%s:%#][%L] : %v");
  spdlog::set_level(static_cast<spdlog::level::level_enum>(1));
  spdlog::flush_on(static_cast<spdlog::level::level_enum>(1));

  SPDLOG_INFO("---watchdog start---");
  std::ifstream fsUptime("/proc/uptime");

  if (fsUptime.is_open()) {
    if (fsUptime.getline(line, 1024 * 2)) {
      SPDLOG_INFO("uptime:{0}", std::string(line, std::strlen(line)));
    }
    fsUptime.close();
  }
  int wtdMode = confGbl.GetWtdMode();

  int hardMode = wtdMode & 0x01;
  int softMode = wtdMode & 0x02;
  int fdWtd = -1;
  if (hardMode) {
    ::system("killall watchdog && sleep 1");
    fdWtd = ::open("/dev/watchdog", O_WRONLY);
    int timeout = confGbl.GetWtdPeriod();
    ioctl(fdWtd, WDIOC_SETTIMEOUT, &timeout);
  }

  pid_t appPid = -1;
  std::string appName = confGbl.GetWtdApp();
  std::string procFile;

  int secNum = 0;
  const int StatPeriod = 300;

  std::string fdSizeTxt;
  std::string vmSizeTxt;
  std::string vmRssSizeTxt;
  std::string threadsTxt;

  int prevUsage = -1;
  for (;;) {
    sleep(1);
    secNum++;
    if (fdWtd > 0) {
      ioctl(fdWtd, WDIOC_KEEPALIVE, 0);
    }
    if (appPid <= 0) {
      appPid = fork();
      if (appPid == 0) {
        prevUsage = -1;
        execlp(appName.c_str(), "xassets", NULL);
        SPDLOG_ERROR("exec {} failed: {}", appName, strerror(errno));
        _exit(127);
      } else if (appPid < 0) {
        SPDLOG_ERROR("fork failed: {}", strerror(errno));
        appPid = -1;
      } else {
        procFile = "/proc/" + std::to_string(appPid) + "/status";
        SPDLOG_INFO("fork pid:{0}", appPid);
      }
    } else {
      int status = 0;
      pid_t waitResult = waitpid(appPid, &status, WNOHANG);
      if (waitResult == appPid) {
        if (WIFEXITED(status)) {
          SPDLOG_ERROR("pid:{} exited with status:{}", appPid,
                       WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
          SPDLOG_ERROR("pid:{} terminated by signal:{}", appPid,
                       WTERMSIG(status));
        } else {
          SPDLOG_ERROR("pid:{} changed state, status:{}", appPid, status);
        }
        appPid = -1;
      } else if (waitResult < 0) {
        if (errno == ECHILD) {
          SPDLOG_ERROR("pid:{} is no longer a child", appPid);
          appPid = -1;
        } else {
          SPDLOG_ERROR("waitpid for pid:{} failed:{}", appPid,
                       strerror(errno));
        }
      } else {
        std::ifstream fs(procFile);
        if (fs.is_open()) {
          while (fs.getline(line, 256)) {
            if (!memcmp(line, "State:", 6)) {
              if (secNum < StatPeriod) {
                break;
              }
            } else if (!memcmp(line, "FDSize:", 7)) {
              fdSizeTxt = string(line, strlen(line));
            } else if (!memcmp(line, "VmSize:", 7)) {
              vmSizeTxt = string(line, strlen(line));
            } else if (!memcmp(line, "VmRSS:", 6)) {
              vmRssSizeTxt = string(line, strlen(line));
            } else if (!memcmp(line, "Threads:", 8)) {
              threadsTxt = string(line, strlen(line));
            }
          }
        }
      }
    }

    if (secNum >= StatPeriod && appPid > 0) {
      SPDLOG_INFO("pid:{0} ,{1},{2},{3},{4}", appPid, fdSizeTxt, vmSizeTxt,
                  vmRssSizeTxt, threadsTxt);

      std::string procStat = "/proc/" + std::to_string(appPid) + "/stat";
      std::ifstream fsStat(procStat);
      if (fsStat.is_open()) {
        if (fsStat.getline(line, 1024 * 2)) {
          std::istringstream iss(string(line, strlen(line)));
          std::vector<std::string> results(
              std::istream_iterator<std::string>{iss},
              std::istream_iterator<std::string>());

          auto usage =
              std::atoi(results[13].c_str()) + std::atoi(results[14].c_str());
          if (prevUsage > 0) {
            int diff = usage - prevUsage;
            auto sysTick = sysconf(_SC_CLK_TCK);

            SPDLOG_INFO("pid:{0} ,cpu:{1:.2f}%", appPid,
                        diff * 100.0f / sysTick / StatPeriod);
            prevUsage = usage;
          } else {
            prevUsage = usage;
          }
        }
      }

      secNum = 0;
    }
  }

  return -1;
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
  if (FLAGS_watchdog) {
    return watchdog();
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

  std::system("ulimit -n 20480");
  ConfigGlobal& confGbl = ConfigGlobal::GetInstance();

  std::string dumpDir = confGbl.GetDumpPath();
  system(("mkdir -p " + dumpDir).c_str());
  // 初始化ExceptionHandler
  google_breakpad::MinidumpDescriptor descriptor(
      dumpDir);  // minidump文件写入到的目录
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

  auto oplog = spdlog::rotating_logger_mt(
      "user_op", confGbl.GetLogDir() + "/user_op.log", max_size, 3);
  oplog->set_pattern("[%m-%d %H:%M:%S.%e][%s:%#][%L] : %v");
  oplog->set_level(static_cast<spdlog::level::level_enum>(2));
  oplog->flush_on(static_cast<spdlog::level::level_enum>(2));

  SPDLOG_INFO("system start");
  if (0 != access("/dev/i2c-5", F_OK)) {
  auto& zigbee = ZigbeeManager::GetInstance();
  }
  auto& web = WebAPI::GetInstance();

  auto& assets = AssetsManager::GetInstance();

  auto& north = NorthManager::GetInstance();

  auto& mach = XDUDManager::GetInstance();

  std::thread recoveryThread(recovery);
  recoveryThread.detach();
  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
