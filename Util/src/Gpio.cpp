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

int Gpio::IN() {
  if (fValue == nullptr) return -1;
  fValue->flush();
  char buffer[2];
  fValue->read(buffer, 2);
  return buffer[0] - '0';
}
int Gpio::OUT(int value) {
  if (fValue == nullptr) return -1;
  fValue->flush();
  if (value == 0) {
    fValue->write("0", 1);
  } else {
    fValue->write("1", 1);
  }
  return 0;
}

}  // namespace util
}  // namespace xassets