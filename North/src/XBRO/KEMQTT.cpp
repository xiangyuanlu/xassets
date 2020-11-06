#include <North/src/Protobuf/XLink.pb.h>
#include <XAssets/North/XBRO/KEMQTT.h>
#include <XAssets/Util/HwAgent.h>
#include <spdlog/spdlog.h>

namespace xassets {

namespace north {

KEMQTT::KEMQTT(string cid, string h, int p, string name)
    : mosqpp::mosquittopp(cid.c_str()), host(h), port(p), name(name) {
  SN = cid;
  topicReg = "mrpc/response/" + SN + "/xbt.v2.SouthCtrl/Register";
  topicPush = "xlink/v1/" + SN + "/bizmod.UpSide/PushValue";
  xassets::RootAttributes ra;
  ra.set_device_id(cid.c_str());
  ra.set_name(name.c_str());
  ra.set_addr("192.168.2.75");

  password = ra.SerializeAsString();
  mosqpp::lib_init();  // Mandatory initialization for mosquitto library

  // client_id
  username_pw_set("register", password.c_str());
  loop_start();

  connect_async(host.c_str(), port, 60);

  tHandle = 0;
  std::cout << "sssss" << std::endl;
  mq = MetricManager::GetInstance().AddMetricQueue();
  std::cout << "sssss11111" << std::endl;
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
    std::cout << "gr" << std::endl;
    auto metrics = mq->GetMetrics();

    if (metrics.empty()) continue;
    xassets::ValpkgBundle vb;
    for (auto m : metrics) {
      auto vp = vb.add_valpkgs();
      vp->set_resource_id(m->ID());
      vp->set_status(m->State());
      vp->set_val(0.1f);
    }

    auto size = vb.ByteSize();
    if (size <= sizeof(buffer)) {
      SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
    } else {
      vb.SerializeToArray(buffer, size);
      publish(NULL, topicPush.c_str(), size, buffer, 1);
      SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
    }
  }
}

void KEMQTT::on_connect(int rc) {
  if (rc == 0) {
    SPDLOG_INFO("mqtt connected:{0}:{1} registed:{2}", host, port, regOK);
    if (!regOK) {
      subscribe(NULL, topicReg.c_str(), 1);
    }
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

void KEMQTT::on_subscribe(int, int /*qos_count*/, const int* /*granted_qos*/) {}
void KEMQTT::on_message(const struct mosquitto_message* msg) {
  SPDLOG_INFO("onmessage mid:{0} topic:{1}", msg->mid, msg->topic);

  if (strcmp(msg->topic, topicReg.c_str()) == 0) {
    xassets::RegisterResponse reg;
    reg.ParseFromArray(msg->payload, msg->payloadlen);
    token = reg.token();
    username_pw_set(token.c_str(), password.c_str());
    SPDLOG_INFO("token : {0}", token);
    regOK = true;
    reconnect_async();
  }
}
}  // namespace north
}  // namespace xassets
