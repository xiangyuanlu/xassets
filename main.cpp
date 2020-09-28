#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>

using namespace std;

int main(int, char**) {
  std::cout << "Hello, world!\n";

  for (int i = 0; i < 100; i++) {
    int sum = 0;
    sum += i;
  }
}
