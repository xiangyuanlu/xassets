
#pragma once

#include <cinatra/nlohmann_json.hpp>

using namespace std;

using json = nlohmann::json;
namespace xassets {

namespace biz {

class ETag {
 public:
  ETag(int index);

 public:
  json ToJson();

 private:
  int index;
};
}  // namespace biz
}  // namespace xassets