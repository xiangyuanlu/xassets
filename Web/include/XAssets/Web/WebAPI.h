#pragma once

#include <cinatra.hpp>

using namespace cinatra;

namespace xassets {
namespace web {

class WebAPI {
 public:
  static WebAPI& GetInstance();

 private:
  http_server* server;

  WebAPI();
  ~WebAPI();
  WebAPI(const WebAPI&) = delete;
  WebAPI& operator=(const WebAPI&) = delete;
};
}  // namespace web
}  // namespace xassets