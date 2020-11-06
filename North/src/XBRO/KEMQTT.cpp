#include <North/src/Protobuf/XLink.pb.h>
#include <XAssets/North/XBRO/KEMQTT.h>
#include <XAssets/Util/HwAgent.h>
#include <spdlog/spdlog.h>

namespace xassets {

namespace north {

KEMQTT::KEMQTT(string cid, string h, int p, string name)
    : mosqpp::mosquittopp(cid.c_str()), host(h), port(p), name(name) {
  SN = cid;
  xassets::RootAttributes ra;
  ra.set_device_id(cid.c_str());
  ra.set_name(name.c_str());
  ra.set_addr("192.168.2.75");

  auto passwd = ra.SerializeAsString();
  mosqpp::lib_init();  // Mandatory initialization for mosquitto library

  // client_id
  username_pw_set("register", passwd.c_str());
  loop_start();

  connect_async(host.c_str(), port, 60);

  tHandle = 0;
  mq = MetricManager::GetInstance().AddMetricQueue();
  if (mq != nullptr) {
    thread trdPublish(&KEMQTT::MetricPublish, this);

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

void KEMQTT::MetricPublish() {
  for (;;) {
    auto metrics = mq->GetMetrics();
  }
}

void KEMQTT::on_connect(int rc) {
  if (rc == 0) {
    SPDLOG_INFO("mqtt connected:{0}:{1}", host, port);
    // subscribe(0, 0, 0);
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
