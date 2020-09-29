#pragma once

#include <cinatra.hpp>
#include <memory>

using namespace cinatra;
using namespace std;

namespace xassets {
namespace web {

class WebAPI {
 public:
  static WebAPI& GetInstance();

 private:
  std::shared_ptr<http_server> server;
  WebAPI();
  ~WebAPI();
  WebAPI(const WebAPI&) = delete;
  WebAPI& operator=(const WebAPI&) = delete;
};
}  // namespace web
}  // namespace xassets