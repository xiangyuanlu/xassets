
#include <XAssets/Web/WebAPI.h>
#include <gflags/gflags.h>

#include <iostream>
#include <thread>

using namespace std;
using namespace xassets::web;

int main(int argc, char** argv) {
  google::SetUsageMessage("xassets");
  google::SetVersionString("1.0.0");

  google::ParseCommandLineFlags(&argc, &argv, true);

  WebAPI& web = WebAPI::GetInstance();

  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
