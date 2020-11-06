#include <XAssets/North/XBRO/KEMQTT.h>
#include <spdlog/spdlog.h>

namespace xassets {

namespace north {

KEMQTT::KEMQTT(string h, int p) : host(h), port(p) {
  mosqpp::lib_init();  // Mandatory initialization for mosquitto library
  loop_start();
  connect_async(host.c_str(), port, 60);

  tHandle = 0;
  mq = MetricManager::GetInstance().AddMetricQueue();
  if (mq != nullptr) {
    thread trdPublish(&KEMQTT::Publish, this);

    tHandle = trdPublish.native_handle();
    trdPublish.detach();
  }
}

KEMQTT::~KEMQTT() {
  if (tHandle != 0) {
    pthread_cancel(tHandle);
  }

  loop_stop();            // Kill the thread
  mosqpp::lib_cleanup();  // Mosquitto library cleanup
}

void KEMQTT::Publish() {
  for (;;) {
    auto metrics = mq->GetMetrics();
  }
}

void KEMQTT::on_connect(int rc) {
  if (rc == 0) {
    SPDLOG_INFO("mqtt connected:{0}:{1}", host, port);
    subscribe(0, 0, 0);
  } else {
    SPDLOG_ERROR("mqtt can not connect to:{0}:{1} error:{2}", host, port, rc);
  }
}
void KEMQTT::on_disconnect(int rc) {
  SPDLOG_ERROR("mqtt disconnected:{0}:{1} error:{2}", host, port, rc);
}
void KEMQTT::on_publish(int mid) {
  std::cout << ">> myMosq - Message (" << mid << ") succeed to be published "
            << std::endl;
}
}  // namespace north
}  // namespace xassets
