#include <XAssets/Util/Gpio.h>

using namespace std;
namespace xassets {

namespace util {

Gpio::Gpio(const string &name, const string &dir, int port, int value) {}

int Gpio::IN() { return 0; }
int Gpio::OUT(int value) { return 0; }

}  // namespace util
}  // namespace xassets