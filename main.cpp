
#include <XAssets/Web/WebAPI.h>
#include <fcntl.h>
#include <getopt.h>
#include <gflags/gflags.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include <iostream>
#include <thread>

using namespace std;
using namespace xassets::web;

int main(int argc, char** argv) {
  google::SetUsageMessage("xassets");
  google::SetVersionString("1.0.0");

  google::ParseCommandLineFlags(&argc, &argv, true);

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

  WebAPI& web = WebAPI::GetInstance();

  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
