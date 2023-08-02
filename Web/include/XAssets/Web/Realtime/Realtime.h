#include <cinatra.hpp>
#include <memory>

void handleStripAbnormal(request& req, response& res);
void InitRealtime(std::shared_ptr<cinatra::http_server> server);