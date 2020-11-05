#include <XAssets/North/XBRO/KEMQTT.h>

namespace xassets {

namespace north {

KEMQTT::KEMQTT(string host, int port) {
  mosqpp::lib_init();  // Mandatory initialization for mosquitto library

  connect_async(host.c_str(), port, 60);
  loop_start();
}

KEMQTT::~KEMQTT() {
  loop_stop();            // Kill the thread
  mosqpp::lib_cleanup();  // Mosquitto library cleanup
}

void KEMQTT::on_connect(int rc) {
  if (rc == 0) {
    std::cout << ">> myMosq - connected with server" << std::endl;
  } else {
    std::cout << ">> myMosq - Impossible to connect with server(" << rc << ")"
              << std::endl;
  }
}
void KEMQTT::on_disconnect(int rc) {
  std::cout << ">> myMosq - disconnection(" << rc << ")" << std::endl;
}
void KEMQTT::on_publish(int mid) {
  std::cout << ">> myMosq - Message (" << mid << ") succeed to be published "
            << std::endl;
}
}  // namespace north
}  // namespace xassets
