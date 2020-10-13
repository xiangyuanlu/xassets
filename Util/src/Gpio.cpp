#include <XAssets/Util/Gpio.h>

#include <fstream>
using namespace std;
namespace xassets {

namespace util {

Gpio::Gpio(const string &name, const string &dir, int port) {
  fstream exp("/sys/class/gpio/export");
  if (exp.is_open() == false) {
    return;
  }
  exp << std::to_string(port) << std::endl;

  fstream direct("/sys/class/gpio/gpio" + std::to_string(port) + "/direction");
  if (direct.is_open() == false) {
    return;
  }
  direct << dir << std::endl;
}

int Gpio::IN() { return 0; }
int Gpio::OUT(int value) { return 0; }

}  // namespace util
}  // namespace xassets