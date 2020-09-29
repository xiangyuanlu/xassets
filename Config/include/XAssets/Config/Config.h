

#pragma once
#include <string>

using namespace std;
namespace xassets {

namespace config {

class Config {
 public:
  string CurrentDir();
  void PeelFile(const string& fileName, const string& prefix,
                const string& path);
  void PeelFile(const string& fileName);

  virtual void Save() = 0;

 private:
};
}  // namespace config
}  // namespace xassets
