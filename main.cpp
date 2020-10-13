
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Config/ConfigGlobal.h>
#include <XAssets/Util/Exec.h>
#include <XAssets/Web/WebAPI.h>
#include <fcntl.h>
#include <getopt.h>
#include <gflags/gflags.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/spdlog.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include <iostream>
#include <thread>

using namespace std;
using namespace xassets::web;
using namespace xassets::config;
using namespace xassets::biz;
using namespace xassets::util;

int main(int argc, char** argv) {
  google::SetUsageMessage("xassets");
  google::SetVersionString("1.0.0");

  google::ParseCommandLineFlags(&argc, &argv, true);

   // file lock
  const char* lockName = "/var/lock/xassets.lock";
  int lockfd = open(lockName, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (-1 == lockfd) {
    fprintf(stderr, "Error opening lock file %s\n", lockName);
    return EXIT_FAILURE;
  }

  if (flock(lockfd, LOCK_EX | LOCK_NB) != 0) {
    fprintf(stderr, "Error locking file %s\n", lockName);
    ::close(lockfd);
    return EXIT_FAILURE;
  }

  // spdlog init

  ConfigGlobal& confGbl = ConfigGlobal::GetInstance();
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

  WebAPI& web = WebAPI::GetInstance();

  AssetsManager& assetMng = AssetsManager::GetInstance();
  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
