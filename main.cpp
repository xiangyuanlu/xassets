
#include <XAssets/Web/WebAPI.h>

#include <iostream>
#include <thread>

using namespace std;
using namespace xassets::web;

int main(int, char**) {
  std::cout << "Hello, world!\n";

  WebAPI& web = WebAPI::GetInstance();

  for (;;) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}
