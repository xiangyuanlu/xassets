#include <North/src/Protobuf/XLink.pb.h>
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/XDUDManager.h>
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/North/XBRO/KEMQTT.h>
#include <XAssets/Util/HwAgent.h>
#include <XAssets/Util/Network.h>
#include <spdlog/spdlog.h>
namespace xassets {

namespace north {

KEMQTT::KEMQTT(string cid, string h, int p, string name)
    : mosqpp::mosquittopp(cid.c_str()), host(h), port(p), name(name) {
  sendAllTele = true;
  SN = cid;
  topicReg = "mrpc/response/" + SN + "/xbt.v2.SouthCtrl/Register";
  topicPush = "xlink/v1/" + SN + "/bizmod.UpSide/PushValue";
  topicResource = "xlink/v1/" + SN + "/bizmod.UpSide/PushResource";
  topicSetMetric = "mrpc/request/" + SN + "/bizmod.DownSide/SetValue/";
  topSetMetricResp = "mrpc/response/" + SN + "/bizmod.DownSide/SetValue/";
  topicGetTele = "mrpc/request/" + SN + "/bizmod.DownSide/GetResource/";
  topGetTeleResp = "mrpc/response/" + SN + "/bizmod.DownSide/GetResource/";

  xassets::RootAttributes ra;
  ra.set_device_id(cid.c_str());
  ra.set_name(name.c_str());
  if (xassets::util::Network::GetBondStatus()) {
    ra.set_addr(xassets::util::Network::GetIpByName("bond0"));
  } else {
    ra.set_addr(xassets::util::Network::GetIpByName("eth0"));
  }

  password = ra.SerializeAsString();
  mosqpp::lib_init();  // Mandatory initialization for mosquitto library

  // client_id
  username_pw_set("register", password.c_str());
  loop_start();

  connect_async(host.c_str(), port, 60);

  tHandle = 0;
}

KEMQTT::~KEMQTT() {
  if (tHandle != 0) {
    pthread_cancel(tHandle);
  }
  loop_stop(true);        // Kill the thread
  mosqpp::lib_cleanup();  // Mosquitto library cleanup
}

void KEMQTT::MetricPublish() {
  int teleCount = 0;
  for (;;) {
    std::this_thread::sleep_for(5ms);
    if (sendAllTele) {
      teleCount = 0;
      publish(NULL, (topicResource + "/Xdr-Resource-Full-Dose").c_str(), 0,
              nullptr, 0);

      auto teleAll = MetricManager::GetInstance().GetAllTelemetry();
      xassets::ResourceBundle rb;
      int num = 0;

      for (auto t : teleAll) {
        auto r = rb.add_resources();
        r->set_resource_id(t->ID());
        r->set_parent_id(t->PID());
        r->set_attributes(t->Attribute());
        num++;
        teleCount++;
        if (num > 1000) {
          auto size = rb.ByteSize();
          if (size >= sizeof(buffer)) {
            SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
          } else {
            rb.SerializeToArray(buffer, size);
            publish(NULL, topicResource.c_str(), size, buffer, 1);
            SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
          }
          rb.clear_resources();
          num = 0;
        }
      }

      auto size = rb.ByteSize();
      if (size >= sizeof(buffer)) {
        SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
      } else if (size > 0) {
        rb.SerializeToArray(buffer, size);
        publish(NULL, topicResource.c_str(), size, buffer, 1);
        SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
      }
      publish(NULL, (topicResource + "/EOF").c_str(), 0, nullptr, 0);
      sendAllTele = false;

      xassets::biz::AssetsManager::GetInstance().Invalidate(1);  // repush value
      xassets::biz::XDUDManager::GetInstance().Invalidate(1);  // repush value
      SPDLOG_INFO("mqtt publish tele count:{0}", teleCount);
    }
    auto teles = mq->GetTelemetry();
    if (teles.empty() == false) {
      xassets::ResourceBundle rb;

      int num = 0;
      for (auto t : teles) {
        auto r = rb.add_resources();
        r->set_resource_id(t->ID());
        r->set_parent_id(t->PID());
        r->set_attributes(t->Attribute());
        num++;
        teleCount++;
        if (num > 1000) {
          auto size = rb.ByteSize();
          if (size >= sizeof(buffer)) {
            SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
          } else {
            rb.SerializeToArray(buffer, size);
            publish(NULL, topicResource.c_str(), size, buffer, 1);
            SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
          }
          rb.clear_resources();
          num = 0;
        }
      }

      auto size = rb.ByteSize();
      if (size >= sizeof(buffer)) {
        SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
      } else {
        rb.SerializeToArray(buffer, size);
        publish(NULL, topicResource.c_str(), size, buffer, 1);
        SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
      }
      SPDLOG_INFO("mqtt publish tele count:{0}", teleCount);
    }

    auto delTeles = mq->GetDelTelemetry();
    if (delTeles.empty() == false) {
      xassets::ResourceBundle rb;

      for (auto t : delTeles) {
        teleCount--;
        auto r = rb.add_resources();
        r->set_resource_id(t->ID());
        r->set_parent_id(t->PID());
        r->set_attributes(t->Attribute());
        r->set_deleted(1);
      }

      auto size = rb.ByteSize();
      if (size >= sizeof(buffer)) {
        SPDLOG_ERROR("mqtt message to big :{0} bytes", size);
      } else {
        rb.SerializeToArray(buffer, size);
        publish(NULL, topicResource.c_str(), size, buffer, 1);
        SPDLOG_DEBUG("mqtt publish message :{0} bytes", size);
      }
      SPDLOG_INFO("mqtt publish tele count:{0}", teleCount);
    }
    auto metrics = mq->GetMetrics();

    if (regOK == false) {
      continue;
    }
    if (metrics.empty()) continue;

    xassets::ValpkgBundle vb;
    for (auto m : metrics) {
      auto vp = vb.add_valpkgs();

      // std::cout << m->ID() << "," << m->State() << "," << m->ValueTxt()
      //           << std::endl;
      vp->set_resource_id(m->ID());
      vp->set_timestamp(m->Time());
      vp->set_status(m->State());
      vp->set_value(m->ValueTxt());
    }

    auto size = vb.ByteSize();
    if (size >= sizeof(buffer)) {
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
      subscribe(&midReg, topicReg.c_str(), 1);
    } else {
      subscribe(&midSetMetric, (topicSetMetric + "#").c_str(), 0);
      int ts;
      subscribe(&ts, (topicGetTele + "#").c_str(), 0);
      sendAllTele = true;
      if (tHandle == 0) {
        mq = MetricManager::GetInstance().AddMetricQueue();
        if (mq != nullptr) {
          thread trdPublish(&KEMQTT::MetricPublish, this);

          tHandle = trdPublish.native_handle();
          trdPublish.detach();
        }
      }
    }
  } else {
    SPDLOG_ERROR("mqtt can not connect to:{0}:{1} error:{2}", host, port, rc);
    if (rc == 4) {  // usr password wrong
      regOK = false;
      username_pw_set("register", password.c_str());
    }
  }
}
void KEMQTT::on_disconnect(int rc) {
  SPDLOG_ERROR("mqtt disconnected:{0}:{1} error:{2}", host, port, rc);
}
void KEMQTT::on_publish(int mid) {
  // std::cout << ">> myMosq - Message (" << mid << ") succeed to be published "
  //           << std::endl;
}

void KEMQTT::on_subscribe(int, int /*qos_count*/, const int* /*granted_qos*/) {}
void KEMQTT::on_message(const struct mosquitto_message* msg) {
  SPDLOG_INFO("onmessage mid:{0} topic:{1}", msg->mid, msg->topic);

  if (strncmp(msg->topic, topicReg.c_str(), topicReg.size()) == 0) {
    xassets::RegisterResponse reg;
    reg.ParseFromArray(msg->payload, msg->payloadlen);
    token = reg.token();
    username_pw_set(token.c_str(), password.c_str());
    SPDLOG_INFO("token : {0}", token);
    regOK = true;

    reconnect_async();
  } else if (strncmp(msg->topic, topicSetMetric.c_str(),
                     topicSetMetric.size()) == 0) {
    xassets::Valpkg vp;
    vp.ParseFromArray(msg->payload, msg->payloadlen);
    auto rid = vp.resource_id();
    auto sv = vp.value();
    auto msgID = string(msg->topic + topicSetMetric.size());
    SPDLOG_INFO("onmessage rid:{0} value:{1} msgid:{2}", rid, sv, msgID);

    auto& mm = xassets::biz::MetricManager::GetInstance();

    auto rc = mm.SetMetric(rid, sv);
    char payload[] = {rc};
    if (rc == 0) {
      publish(NULL, (topSetMetricResp + msgID + "/OK").c_str(), 1, payload, 0);
    } else {
      publish(NULL, (topSetMetricResp + msgID + "/FAIL").c_str(), 1, payload,
              0);
    }
    SPDLOG_INFO("onmessage rc:{0} ", rc);
  } else if (strncmp(msg->topic, topicGetTele.c_str(), topicGetTele.size()) ==
             0) {
    string topGetResource = msg->topic;
    string req = "request";
    topGetResource = topGetResource.replace(topGetResource.find("request"),
                                            req.size(), "response");
    topGetResource += "/OK";
    publish(NULL, topGetResource.c_str(), 0, NULL, 0);
    SPDLOG_INFO("onmessage topic:{0}", topGetResource);
    sendAllTele = true;
  }
}
}  // namespace north
}  // namespace xassets
