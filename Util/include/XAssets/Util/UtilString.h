#pragma once

#include <string>
#include <vector>

using namespace std;
namespace xassets {

namespace util {

class UtilString {
 public:
  static vector<string> splitString(const string &str, const string &pattern,
                                    int n = -1);
  static bool containString(const string &src, const string &patten);
};
}  // namespace util
}  // namespace xassets