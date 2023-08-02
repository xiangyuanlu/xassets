#pragma once

#include <string>
#include <vector>
#include <regex>

using namespace std;
namespace xassets {

namespace util {

class UtilString {
 public:
  static vector<string> splitString(const string &str, const string &pattern,
                                    int n = -1);
  static bool containString(const string &src, const string &patten);

  static int HexStringToInt(const string &srcStr);

  static void StringToHexIntArray(const string &inputHexStr, char *output, int len);

  static string IntArrayToString(const uint16_t *input, int len);

  static string LTrimToString(const string &str);
  static string RTrimToString(const string &str);
  static string TrimString(const string &str);
};
}  // namespace util
}  // namespace xassets