
#include <XAssets/Biz/Firmware.h>
#include <XAssets/Config/ConfigGlobal.h>

#include <fstream>

using namespace std;
using namespace xassets::config;

namespace xassets {
namespace biz {
Firmware::Firmware() {}
Firmware::~Firmware() {}
Firmware& Firmware::GetInstance() {
  static Firmware firm;
  return firm;
}

int Firmware::Reload() {
  auto& cfgGbl = ConfigGlobal::GetInstance();

  std::ifstream file(cfgGbl.GetUploadPath() + "/strip.firm",
                     std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    return -1;
  }
  std::streamsize size = file.tellg();
  file.seekg(0, std::ios::beg);

  buffer.clear();
  if (file.read(buffer.data(), size)) {
    return 0;
  }
  return -2;
}

tuple<char*, int> Firmware::GetBegin() { return {tmpBuffer, 0}; }
tuple<char*, int> Firmware::GetData() { return {tmpBuffer, 0}; }
tuple<char*, int> Firmware::GetFinish() { return {tmpBuffer, 0}; }
tuple<char*, int> Firmware::GetActive() { return {tmpBuffer, 0}; }
}  // namespace biz
}  // namespace xassets
