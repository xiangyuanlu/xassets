
#include <XAssets/Biz/AssetStrip.h>
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/FirmwareManager.h>
#include <XAssets/Biz/Monitor/MetricManager.h>
#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Config/ConfigStrip.h>
#include <XAssets/Util/Base64.h>
#include <spdlog/spdlog.h>

#include <array>
#include <chrono>
#include <iomanip>
#include <strstream>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::config;
namespace xassets {
namespace biz {

AssetStrip::AssetStrip(int idx, int addr, int trycnt, string esnTxt,
                       string name, string ver,
                       string insModTxt,  // instal mode
                       shared_ptr<transfer::Channel> channel)
    : index(idx),
      addr(addr),
      tryCnt(trycnt),
      esn(esnTxt),
      name(name),
      version(ver),
      insMod(insModTxt),
      channel(channel) {
  if (index <= 0) {  // add to config
    index =
        ConfigStrip::GetInstance().AddStrip(addr, name, version, channel->ID());
  }

  timeUpdate = std::time(nullptr);

  auto pInfo = channel->PortInfo();
  auto comName = std::get<0>(pInfo);
  masterPort = std::stoi(comName.substr(3)) - 1;
  if (masterPort < 0) masterPort = 0;
  std::stringstream stream;
  stream << "0_" << comName.substr(3) << std::setfill('0') << std::setw(2)
         << addr;
  cid = stream.str();
  AddTelemetry("project_root");
  AddTelemetry(
      "1_1_0", "内置温度(上)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[0] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[0];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });

  AddTelemetry(
      "1_2_0", "内置温度(中)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[1] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[1];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_3_0", "内置温度(下)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[2] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[2];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_4_0", "外置温度(上)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[3] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[3];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_5_0", "外置温度(中)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[4] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[4];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_6_0", "外置温度(下)", "float", "°C", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[5] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[5];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_7_0", "内置湿度(上)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[6] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[6];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_8_0", "内置湿度(中)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[7] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[7];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_9_0", "内置湿度(下)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[8] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[8];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_10_0", "内置湿度(上)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[9] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[9];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_11_0", "内置湿度(中)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[10] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[10];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });
  AddTelemetry(
      "1_12_0", "内置湿度(下)", "float", "%RH", [&]() -> shared_ptr<Metric> {
        static int prevValue = 0xffff;
        static int prevTime = 0;
        int nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = 0x8000;
        } else if (collection != 0) {
          nValue = 0x8030;  // stop sample
        } else if (envVal[11] == 0x7fee) {
          nValue = 0x8003;  // not normal value
        } else {
          nValue = envVal[11];
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue >= 0x8000) {
            return make_shared<Metric>(nValue & 0xff);
          } else {
            return make_shared<Metric>(EnvTxt(nValue));
          }
        }
        return nullptr;
      });

  AddTelemetry("1_13_0", "U位长度", "int", "U", [&]() -> shared_ptr<Metric> {
    static int prevValue = 0xffff;
    static int prevTime = 0;
    int nValue = 0;

    if (timeout > MaxTimeout) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x8030;  // stop sample
    } else {
      nValue = UNum;
    }

    if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
        (prevTime - timeInvalid > ValuePushMax)) {
      prevTime = timeInvalid;
      prevValue = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry(
      "1_14_0", "固件版本号", "string", "", [&]() -> shared_ptr<Metric> {
        static std::string prevValue = "";
        static int prevTime = 0;
        std::string nValue = 0;

        if (timeout > MaxTimeout) {
          nValue = "to";
        } else if (collection != 0) {
          nValue = "ss";  // stop sample
        } else {
          nValue = version;
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue == "to") {
            return make_shared<Metric>(0);
          } else if (nValue == "ss") {
            return make_shared<Metric>(30);
          } else {
            if (nValue.empty()) {
              return nullptr;
            }
            return make_shared<Metric>("V" + nValue);
          }
        }
        return nullptr;
      });

  AddTelemetry("2_2_0", "设备型号", "int", "", [&]() -> shared_ptr<Metric> {
    static int prevValue = 0xffff;
    static int prevTime = 0;
    int nValue = 0;

    if (timeout > MaxTimeout) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x8030;  // stop sample
    } else {
      nValue = stripType;
    }

    if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
        (prevTime - timeInvalid > ValuePushMax)) {
      prevTime = timeInvalid;
      prevValue = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry("2_3_0", "地址码", "string", "", [&]() -> shared_ptr<Metric> {
    static int prevValue = 0xffff;
    static int prevTime = 0;
    int nValue = 0;

    if (timeout > MaxTimeout) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x8030;  // stop sample
    } else {
      nValue = addr;
    }

    if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
        (prevTime - timeInvalid > ValuePushMax)) {
      prevTime = timeInvalid;
      prevValue = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(std::to_string(nValue));
      }
    }
    return nullptr;
  });

  AddTelemetry("2_4_0", "安装模式", "string", "", [&]() -> shared_ptr<Metric> {
    static int prevValue = 0xffff;
    static int prevTime = 0;
    int nValue = 0;

    if (timeout > MaxTimeout) {
      nValue = 0x8000;
    } else if (collection != 0) {
      nValue = 0x8030;  // stop sample
    } else {
      nValue = (insMod == "U") ? 0 : 1;
    }

    if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
        (prevTime - timeInvalid > ValuePushMax)) {
      prevTime = timeInvalid;
      prevValue = nValue;

      if (nValue >= 0x8000) {
        return make_shared<Metric>(nValue & 0xff);
      } else {
        return make_shared<Metric>(nValue == 0 ? "上安装" : "下安装");
      }
    }
    return nullptr;
  });

  AddTelemetry("2_5_0", "ESN", "string", "", [&]() -> shared_ptr<Metric> {
    static string prevValue = "";
    static int prevTime = 0;
    string nValue = "";

    if (timeout > MaxTimeout) {
      nValue = "to";
    } else if (collection != 0) {
      nValue = "ss";  // stop sample
    } else {
      nValue = esn;
    }

    if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
        (prevTime - timeInvalid > ValuePushMax)) {
      prevTime = timeInvalid;
      prevValue = nValue;

      if (nValue == "to") {
        return make_shared<Metric>(0);
      } else if (nValue == "ss") {
        return make_shared<Metric>(30);
      } else {
        if (nValue.empty()) {
          return nullptr;
        }
        return make_shared<Metric>(nValue);
      }
    }
    return nullptr;
  });

  AddTelemetry("3_202_0", "机柜信息表", "string", "", nullptr,
               [&](string args) -> int {
                 int rc = 0;
                 try {
                   json js = json::parse(args);
                   if (js.is_null()) {
                     return 1;
                   }

                   auto uBegin = js["begin"].get<int>();
                   auto uCabInfos = js["u_info"];

                   char cabInfo[256] = {0};
                   int u_num = 0;
                   for (auto jsU : uCabInfos) {
                     auto tid = jsU["id"].get<string>();
                     auto u_len = jsU["u_len"].get<int>();
                     auto sts = jsU["status"].get<int>();

                     auto idV = std::strtoull(tid.c_str(), NULL, 16);
                     cabInfo[u_num * 10 + 0] = (idV >> 56) & 0xff;
                     cabInfo[u_num * 10 + 1] = (idV >> 48) & 0xff;
                     cabInfo[u_num * 10 + 2] = (idV >> 40) & 0xff;
                     cabInfo[u_num * 10 + 3] = (idV >> 32) & 0xff;
                     cabInfo[u_num * 10 + 4] = (idV >> 24) & 0xff;
                     cabInfo[u_num * 10 + 5] = (idV >> 16) & 0xff;
                     cabInfo[u_num * 10 + 6] = (idV >> 8) & 0xff;
                     cabInfo[u_num * 10 + 7] = (idV >> 0) & 0xff;
                     cabInfo[u_num * 10 + 8] = u_len;
                     cabInfo[u_num * 10 + 9] = sts;
                     u_num++;
                   }

                   rc = SetCabInfo(uBegin, cabInfo, u_num);

                 } catch (const exception& e) {
                   rc = 3;
                 }
                 return rc;
               });
  AddTelemetry(
      "3_203_0", "LED控制策略", "string", "",
      [&]() -> shared_ptr<Metric> {
        static string prevValue = "";
        static int prevTime = 0;
        string nValue = "";

        if (timeout > MaxTimeout) {
          nValue = "to";
        } else if (collection != 0) {
          nValue = "ss";  // stop sample
        } else {
          nValue = led_tac;
        }

        if ((timeInvalid - prevTime > ValuePushMax) || (nValue != prevValue) ||
            (prevTime - timeInvalid > ValuePushMax)) {
          prevTime = timeInvalid;
          prevValue = nValue;

          if (nValue == "to") {
            return make_shared<Metric>(0);
          } else if (nValue == "ss") {
            return make_shared<Metric>(30);
          } else {
            if (nValue.empty()) {
              return nullptr;
            }
            return make_shared<Metric>(nValue);
          }
        }
        return nullptr;
      },
      [&](string args) -> int {
        int rc = SetLedTac(args);
        if (rc == 0) {
          // ReadLedTac();
          led_tac = args;
          Invalidate();
        }
        return rc;
      });
}

void AssetStrip::Dispose() {
  collection = 1;
  if (mpTelemetry[cid] != nullptr) {
    MetricManager::GetInstance().DelTelemetry(mpTelemetry[cid]);
  }

  ConfigStrip::GetInstance().DeleteStrip(index);

  SPDLOG_DEBUG("strip delete: id:[{0}:{1}] esn:[{2}]", channel->ID(), addr,
               esn);
}

json AssetStrip::ToJson() {
  json j;

  auto portInfo = channel->PortInfo();
  j["esn"] = esn;
  j["rid"] = rid;
  j["name"] = name;
  j["retry"] = tryCnt;
  j["protocol_v"] = version == "" ? "??" : "V" + version;
  j["primary_port"] = std::get<0>(portInfo);
  j["standby_port"] = std::get<1>(portInfo);
  j["w_channel"] = std::get<2>(portInfo);
  j["addr"] = addr;
  j["comm_status"] = timeout > MaxTimeout ? 1 : 0;
  j["collect_status"] = collection;
  j["instal_mode"] =
      (insMod == "") ? "??" : (insMod == "U" ? "上安装" : "下安装");
  std::stringstream ss;
  ss << std::put_time(std::localtime(&timeUpdate), "%H:%M:%S");
  j["time"] = ss.str();  // std::time(nullptr);
  return j;
}

json AssetStrip::JsonDetial() {
  json js;

  json jsBase;
  jsBase["id"] = rid;
  jsBase["name"] = name;
  jsBase["type"] = 1;  // 1 wired, 2 wireless
  auto port = channel->PortInfo();
  jsBase["primary_port"] = std::get<0>(port);
  jsBase["standby_port"] = std::get<1>(port);
  jsBase["addr"] = addr;
  jsBase["u_length"] = UNum;

  json jsDevice;
  jsDevice["comm_status"] = timeout > MaxTimeout ? 1 : 0;
  jsDevice["signal"] = 0;
  jsDevice["power_status"] = 0;
  jsDevice["self_status"] = self_status;
  jsDevice["red_status"] = 0;
  jsDevice["blue_status"] = 0;
  jsDevice["green_status"] = 0;

  std::stringstream ss;
  ss << std::put_time(std::localtime(&timeUpdate), "%H:%M:%S");
  jsDevice["time"] = ss.str();

  json jsEnv;
  jsEnv["inner_up"]["temperature"] = EnvTxt(envVal[0]);
  jsEnv["inner_up"]["humidity"] = EnvTxt(envVal[6]);
  jsEnv["inner_mid"]["temperature"] = EnvTxt(envVal[1]);
  jsEnv["inner_mid"]["humidity"] = EnvTxt(envVal[7]);
  jsEnv["inner_down"]["temperature"] = EnvTxt(envVal[2]);
  jsEnv["inner_down"]["humidity"] = EnvTxt(envVal[8]);
  jsEnv["out_up"]["temperature"] = EnvTxt(envVal[3]);
  jsEnv["out_up"]["humidity"] = EnvTxt(envVal[9]);
  jsEnv["out_mid"]["temperature"] = EnvTxt(envVal[4]);
  jsEnv["out_mid"]["humidity"] = EnvTxt(envVal[10]);
  jsEnv["out_down"]["temperature"] = EnvTxt(envVal[5]);
  jsEnv["out_down"]["humidity"] = EnvTxt(envVal[11]);
  jsEnv["time"] = ss.str();

  js["base_info"] = jsBase;
  js["dev_status"] = jsDevice;
  js["temp_humi"] = jsEnv;

  return js;
}

string AssetStrip::ESN() { return esn; }
string AssetStrip::RID() { return rid; }
string AssetStrip::ChannelID() {
  if (channel == nullptr) return "";
  return channel->ID();
}

int AssetStrip::Collection(bool enable) {
  int sts = enable ? 0 : 1;

  if (collection != sts) {
    if (collection < 0) {
      if (channel != nullptr) {
        auto pc = dynamic_pointer_cast<PairChannel>(channel);
        if (pc != nullptr) {
          pc->AddPeriod(
              std::dynamic_pointer_cast<Transaction>(shared_from_this()));
        }
      }
    }
    if ((collection == 1) && sts == 0) {
      this->state = StripState::QueryESN;
    }
    collection = sts;
    if (collection != 0) {
      for (int i = 0; i < sizeof(envChg) / sizeof(int); i++) {
        envChg[i] = 0xffff;
      }

      Invalidate();
    }
  }
  return 0;
}
vector<shared_ptr<ETag>> AssetStrip::GetTags() {
  vector<shared_ptr<ETag>> vect;

  for (int i = 0; i < UNum; i++) {
    if (etags[i]->IsDummy() == false) {
      vect.push_back(etags[i]);
    }
  }
  return vect;
}

bool AssetStrip::Match(const string& pPort, const string& sPort,
                       const string& cSts, const string& addrTxt) {
  // if (state != CheckUChange) {
  //   return false;
  // }
  if (pPort != "" || sPort != "") {
    auto portInfo = channel->PortInfo();
    if (pPort != "" && pPort != std::get<0>(portInfo)) return false;

    if (sPort != "" && sPort != std::get<1>(portInfo)) return false;
  }

  if (cSts == "true") {
    if (collection != 0) return false;
  } else if (cSts == "false") {
    if (collection != 1) return false;
  }

  if (addrTxt != "") {
    if (std::to_string(addr) != addrTxt) return false;
  }

  return true;
}

bool AssetStrip::Match(int sts, const string& trid) {
  int s = timeout > 3 ? 1 : 0;
  if (sts >= 0 && sts != s) {
    return false;
  }
  if (!trid.empty()) {
    if (rid.find(trid) == string::npos && name.find(trid) == string::npos) {
      return false;
    }
  }
  return true;
}

int AssetStrip::UpdateAsset(const string& trid) {
  auto txtBuf = trid.c_str();

  int len = trid.size() > 20 ? 20 : trid.size();
  if (len & 0x01) {
    len += 1;
  }
  char buffer[20] = {0};
  for (int i = 0; i < len; i++) {
    buffer[i] = txtBuf[i + 1 - ((i & 0x01) << 1)];
  }
  auto req =
      channel->SetAsync(addr, 0x10, 0x250, 10, const_cast<char*>(buffer), 20);
  if (req == nullptr) return 1;

  auto res = req->Wait(500);
  if (res == nullptr) {
    return 2;
  }
  if (res->OK()) {
    this->rid = trid;
  }
  state = QueryESN;
  return 0;
}

int AssetStrip::UpdateAsset(const string& trid, int insMOd, int retry,
                            const string nPrefix) {
  if (trid != rid) {
    auto rc = UpdateAsset(trid);
    if (rc != 0) return rc;
  }

  name = nPrefix + to_string(addr);
  tryCnt = retry;
  ConfigStrip::GetInstance().UpdateStrip(addr, name, tryCnt);

  char args[4] = {0};
  args[0] = 0x00;
  args[1] = 0x09;
  args[2] = 0xee;
  args[3] = 0xee;
  if (insMOd != 0) {
    args[2] = 0x11;
    args[3] = 0x11;
  }
  auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(args), 4);
  if (req == nullptr) {
    return 2;
  }
  return 0;
}

int AssetStrip::ReadLedTac() {
  auto req = channel->QueryAsync(addr, 0x03, 0x280, 2);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(1000);
  if (resp == nullptr) {
    return -2;
  }
  string temp = resp->Dump();
  while (temp.find(' ') != -1) {
    temp.erase(temp.find(' '), 1);
  }
  led_tac = temp.substr(6, 8);
}

int AssetStrip::SetLedTac(const string& info) {
  int len = info.size();
  if (len != 8) {
    return -1;
  }

  char args[4] = {0};
  for (int i = 0; i < len; i += 2) {
    string ss = info.substr(i, 2);
    char* end;
    int data = static_cast<int>(strtol(ss.c_str(), &end, 16));
    args[i / 2] = (char)data;
  }

  auto req =
      channel->SetAsync(this->addr, 0x10, 0x280, 2, const_cast<char*>(args), 4);
  if (req == nullptr) return -1;

  auto resp = req->Wait(500);
  if (resp == nullptr) return -2;
  if (resp->OK() == false) {
    return -3;
  }
  return 0;
}

int AssetStrip::SetCabInfo(int index, const string& id, int uLen, int status) {
  char args[10] = {0};

  auto idV = std::strtoull(id.c_str(), NULL, 16);
  args[0] = (idV >> 56) & 0xff;
  args[1] = (idV >> 48) & 0xff;
  args[2] = (idV >> 40) & 0xff;
  args[3] = (idV >> 32) & 0xff;
  args[4] = (idV >> 24) & 0xff;
  args[5] = (idV >> 16) & 0xff;
  args[6] = (idV >> 8) & 0xff;
  args[7] = (idV >> 0) & 0xff;
  args[8] = uLen;
  args[9] = status;
  auto req = channel->SetAsync(this->addr, 0x10, 0x300 + 5 * index, 5,
                               const_cast<char*>(args), 10);
  if (req == nullptr) return -1;

  auto resp = req->Wait(500);
  if (resp == nullptr) return -2;
  if (resp->OK() == false) {
    return -3;
  }

  return 0;
}

int AssetStrip::SetCabInfo(int startIndex, const char* uInfos, int uCnt) {
  char args[256] = {0};

  while ((startIndex < this->UNum) && (uCnt > 0)) {
    int bn = BulkNum;
    if (bn > uCnt) {
      bn = uCnt;
    }
    for (int i = 0; i < bn; i++) {
      for (int j = 0; j < 10; j++) {
        args[10 * i + j] = uInfos[10 * i + j];
      }
    }
    auto req = channel->SetAsync(this->addr, 0x10, 0x300 + 5 * startIndex,
                                 5 * bn, const_cast<char*>(args), 10 * bn);
    if (req == nullptr) return -1;

    auto resp = req->Wait(1000);
    if (resp == nullptr) return -2;
    if (resp->OK() == false) {
      return -3;
    }
    startIndex += bn;
    uCnt -= bn;
  }

  return 0;
}

int AssetStrip::SetTagInfo(int u_pos, const string& infoBase64) {
  string base64Raw;
  try {
    base64Raw = base64_decode(infoBase64, false);
  } catch (const exception& e) {
    return -10;
  }

  auto txtBuf = base64Raw.c_str();
  int datalimit = 1200;
  int dataLen = base64Raw.size() > datalimit ? datalimit : base64Raw.size();
  char buf[255] = {0};
  int index = 0;
  int i_arr[5] = {0, 240, 480, 720, 960};
  while (index < dataLen) {
    //查询标签状态是否写入完成
    auto reqStatus = channel->QueryAsync(addr, ModbusReadBytes, 0x140, 1);
    if (reqStatus == nullptr) {
      return -1;
    }
    auto resStatus = reqStatus->Wait(1000);
    if (resStatus == nullptr) {
      return -2;
    }
    if (resStatus->GetUint16(0) == 0) {
      std::this_thread::sleep_for(100ms);
      continue;
    }

    memset(buf, 0, 255);
    int sendLen = dataLen - index < 240 ? dataLen - index : 240;
    memcpy(buf + 9, txtBuf + index, sendLen);

    buf[0] = sendLen + 8;
    buf[1] = 0x03;
    buf[2] = u_pos;
    int i = index / 240;
    int dOffset = i_arr[i];
    if (i_arr[i] != index) {
      dOffset = i_arr[i + 1];
    }
    buf[3] = dOffset >> 8;
    buf[4] = dOffset & 0xff;
    buf[5] = dataLen >> 8;
    buf[6] = dataLen & 0xff;
    buf[7] = sendLen >> 8;
    buf[8] = sendLen & 0xff;

    auto req =
        channel->QueryAsync(addr, 0x43, const_cast<char*>(buf), sendLen + 9);
    if (req == nullptr) {
      return -3;
    }

    auto res = req->Wait(4000);
    if (res == nullptr) {
      return -4;
    }

    if (res->OK() == false) {
      return -5;
    }
    index += sendLen;
    if (index >= datalimit) {
      break;
    }
  }
  return 0;
}

int AssetStrip::ReadTagInfo(int u_pos, string& info64) {
  char buf[5] = {0};
  string info = "";
  buf[0] = 0x04;
  buf[1] = 0x02;
  buf[2] = u_pos;
  int i_arr[5] = {0, 240, 480, 720, 960};
  int cur_len = 0;
  for (int i = 0; i < 5; i++) {
    buf[3] = i_arr[i] >> 8;
    buf[4] = i_arr[i] & 0xff;
    auto req = channel->QueryAsync(addr, 0x43, const_cast<char*>(buf), 5);
    if (req == nullptr) {
      return -1;
    }

    auto res = req->Wait(4000);
    if (res == nullptr) {
      return -2;
    }
    int total_len = res->GetUint16(2);
    cur_len += res->GetUint16(3);
    info += res->GetString(8);
    if (total_len <= cur_len) {
      break;
    }
  }
  info64 = base64_encode(info, false);
  return 0;
}

int AssetStrip::SetTagULen(int u_pos, int len) {
  char args[10] = {0};
  args[0] = 9;
  args[1] = 3;
  args[2] = u_pos;
  args[3] = 0x12;
  args[4] = 0xc0;
  args[5] = 0;
  args[6] = 1;
  args[7] = 0;
  args[8] = 1;
  args[9] = len;

  auto req = channel->QueryAsync(addr, 0x43, const_cast<char*>(args), 10);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(4000);
  if (resp == nullptr) {
    return -2;
  }

  if (resp->OK() == false) {
    return -3;
  }
  return 0;
}
int AssetStrip::Upgrade(int state) {
  if (state < 0) {
    return upgradeSts;
  }
  upgradeSts = state;
  return 0;
}

int AssetStrip::Invalidate() {
  timeInvalid = std::time(nullptr);
  for (auto tele : mpTelemetry) {
    tele.second->Invalidate();
  }
}

string AssetStrip::EnvTxt(int val) {
  if (val >= 0x7fff) return "--";
  if (val == 0x7fee) return "Error";
  stringstream ss;
  ss << fixed << setprecision(2) << val * 0.01f;
  return ss.str();
}

void AssetStrip::AddTelemetry(string parentId) {
  auto telem = std::make_shared<Telemetry>(parentId, cid, name);

  mpTelemetry[cid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void AssetStrip::AddTelemetry(string id, string name, string vtype, string unit,
                              function<shared_ptr<Metric>()> getter) {
  auto tid = cid + "_" + id;
  auto telem =
      std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit, getter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

void AssetStrip::AddTelemetry(string id, string name, string vtype, string unit,
                              function<shared_ptr<Metric>()> getter,
                              function<int(string)> setter) {
  auto tid = cid + "_" + id;
  auto telem = std::make_shared<Telemetry>(cid, tid, id, name, vtype, unit,
                                           getter, setter);

  mpTelemetry[tid] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);
}

int AssetStrip::DO() {
  auto pc = dynamic_pointer_cast<PairChannel>(channel);
  auto rc = 0;
  if (upgradeSts > 0) {
    auto& fm = FirmwareManager::GetInstance();

    SPDLOG_DEBUG("{0} upgrade: begin", esn);
    auto firmFrm = fm.GetBegin(masterPort);
    auto args = std::get<0>(firmFrm);
    auto len = std::get<1>(firmFrm);
    auto resp = pc->Set(addr, 0x41, args, len);
    if (resp == nullptr) {
      upgradeSts = -1;
      return 0;
    }
    int frmNum = 1;
    while (true) {
      SPDLOG_DEBUG("{0} upgrade: frame[{1}]", esn, frmNum);
      firmFrm = fm.GetData(masterPort);
      args = std::get<0>(firmFrm);
      len = std::get<1>(firmFrm);
      if (args == nullptr) {
        break;
      }
      resp = pc->Set(addr, 0x41, args, len);
      if (resp == nullptr) {
        upgradeSts = -2;
        break;
      }
      upgradeSts = frmNum > 1 ? frmNum - 1 : frmNum;

      frmNum++;
    }
    if (upgradeSts < 0) {
      return 0;
    }

    SPDLOG_DEBUG("{0}  upgrade: finish", esn);
    firmFrm = fm.GetFinish(masterPort);
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    resp = pc->Set(addr, 0x41, args, len);
    if (resp == nullptr) {
      upgradeSts = -3;
      return 0;
    }
    SPDLOG_DEBUG("{0}  upgrade: active", esn);
    firmFrm = fm.GetActive(masterPort);
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    resp = pc->Set(addr, 0x41, args, len);
    if (resp == nullptr) {
      // upgradeSts = -4;
      // return 0;
    }
    upgradeSts = 0;
    state = QueryESN;
    std::this_thread::sleep_for(2000ms);  // smaller??
    return 0;
  }

  if (collection != 0) {
    std::this_thread::sleep_for(10ms);
    return 0;
  }
  switch (state) {
    case QueryESN: {  // query esn

      auto resp = pc->Query(addr, ModbusReadBytes, 0x200, 10);
      if (resp != nullptr) {
        timeout = 0;
        esn = resp->GetCString();
        if (resetNum == 0) {
          state = QueryRID;
        } else {
          state = QueryInfo;
        }

      } else {
        timeout++;
      }
    } break;
    case QueryRID: {
      auto resp = pc->Query(addr, ModbusReadBytes, 0x250, 10);
      if (resp != nullptr) {
        timeout = 0;
        auto trid = resp->GetCString();

        if (esn == trid) {
          rid = "PMS" + trid.substr(7);
        } else {
          rid = trid;
        }

        state = QueryInfo;
      } else {
        timeout++;
      }
      break;
    }
    case QueryInfo: {  // query ,u ,version

      auto resp = pc->Query(addr, ModbusReadBytes, 0x00, 10);
      if (resp != nullptr) {
        timeout = 0;

        stripType = resp->GetUint16(0);

        UNum = resp->GetUint16(3);
        if (UNum > 64) {
          UNum = 64;
        }
        if (stripType == 4) {
          for (int i = 0; i < UNum; i++) {
            if (i == 1) {
              if (etags[i] == nullptr) {
                etags[i] = make_shared<ETag>(esn, cid, i);
              } else {
                etags[i]->Update(esn);
              }
            } else {
              etags[i] = make_shared<ETag>();
            }
          }
        } else {
          for (int i = 0; i < UNum; i++) {
            if (etags[i] == nullptr) {
              etags[i] = make_shared<ETag>(esn, cid, i);
            } else {
              etags[i]->Update(esn);
            }
          }
        }

        auto verNum = resp->GetUint16(4);
        switch (verNum >> 8) {
          case 0x3c:
            version = "4.6." + to_string(verNum & 0xff);
            break;
          case 48:
            version = "4.8." + to_string(verNum & 0xff);
            break;
          case 46:
            version = "4.6." + to_string(verNum & 0xff);
            break;
        }

        auto insV = resp->GetUint16(9);

        if (insV == 0xeeee) {
          insMod = "U";
        } else if (insV == 0x1111) {
          insMod = "L";
        } else {
          insMod = "";
        }
        SPDLOG_DEBUG(
            "strip info: id:[{0}:{1}] esn:[{2}] ver:[{3}] u:[{4}] ins:{5}",
            channel->ID(), addr, esn, version, UNum, insMod);

        state = QuerySelfCheck;

        ConfigStrip::GetInstance().UpdateStrip(index, esn, insMod, version);
      } else {
        timeout++;
      }
    } break;
    case QuerySelfCheck: {
      auto resp = pc->Query(addr, 02, 0x140, 8);
      if (resp != nullptr) {
        timeout = 0;
        self_status = "";
        for (int index = 0; index < 8; index++) {
          if (resp->GetBit(index)) {
            if (self_status.size() == 0) {
              self_status += "告警";
            }
            self_status += index == 0 ? "，通信异常" : "";
            self_status += index == 1 ? "，U位不匹配，" : "";
            self_status += index == 2 ? "，温度异常" : "";
            self_status += index == 3 ? "，EIC异常" : "";
          }
        }
        if (self_status.size() == 0) {
          self_status = "正常";
        }
        state = QueryUStatus;
      } else {
        timeout++;
      }

      break;
    }
    case QueryUStatus: {
      // SPDLOG_DEBUG("strip status:{0}", channel->ID());
      int leftNum = UNum;
      int index = 0;
      while (leftNum > 0) {
        int qNum = BulkNum;
        if (qNum > leftNum) {
          qNum = leftNum;
        }

        if (version.find("4.8") == 0) {
          auto resp =
              pc->Query(addr, 4, 0x2000 + index * 5 * BulkNum, qNum * 5);
          if (resp != nullptr) {
            timeout = 0;
            for (int i = 0; i < qNum; i++) {
              auto tag = etags[index * BulkNum + i];
              if (tag != nullptr) {
                tag->Update(
                    resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                    resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                    resp->GetUint16(4 + i * 5));
              }
            }
          } else {
            timeout++;
          }
        } else {
          auto resp = pc->Query(addr, 4, 0 + index * 4 * BulkNum, qNum * 4);
          if (resp != nullptr) {
            timeout = 0;
            for (int i = 0; i < qNum; i++) {
              auto tag = etags[index * BulkNum + i];
              if (tag != nullptr) {
                tag->Update(
                    resp->GetUint16(0 + i * 4), resp->GetUint16(1 + i * 4),
                    resp->GetUint16(2 + i * 4), resp->GetUint16(3 + i * 4), 0);
              }
            }
          } else {
            timeout++;
          }
        }

        leftNum -= qNum;
        index++;
      }
      if (stateNext == CheckUChange) {
        stateNext = QueryESN;
        state = CheckUChange;
      } else {
        state = QueryULed;
      }

    } break;
    case QueryULed: {
      auto resp = pc->Query(addr, 3, 0x100, UNum);
      if (resp != nullptr) {
        timeout = 0;
        for (int i = 0; i < UNum; i++) {
          auto tag = etags[i];
          if (tag != nullptr) {
            tag->Update(resp->GetUint16(i) & 0xff);
          }
        }
        state = CheckUChange;
        if (version.find("4.8") == 0) {
          state = QueryCabInfo;
        }
      } else {
        timeout++;
      }
      break;
    }
    case QueryCabInfo: {
      int leftNum = UNum;
      int index = 0;
      while (leftNum > 0) {
        int qNum = BulkNum;
        if (qNum > leftNum) {
          qNum = leftNum;
        }

        auto resp = pc->Query(addr, 3, 0x300 + index * 5 * BulkNum, qNum * 5);
        if (resp != nullptr) {
          timeout = 0;
          for (int i = 0; i < qNum; i++) {
            auto tag = etags[index * BulkNum + i];
            if (tag != nullptr) {
              tag->UpdateCabInfo(
                  resp->GetUint16(0 + i * 5), resp->GetUint16(1 + i * 5),
                  resp->GetUint16(2 + i * 5), resp->GetUint16(3 + i * 5),
                  resp->GetUint16(4 + i * 5));
            }
          }
        } else {
          timeout++;
        }

        leftNum -= qNum;
        index++;
      }
      state = QueryLedTac;
      break;
    }
    case QueryLedTac: {
      auto resp = channel->Query(addr, 0x03, 0x280, 2);
      if (resp != nullptr) {
        timeout = 0;
        string temp = resp->Dump();
        while (temp.find(' ') != -1) {
          temp.erase(temp.find(' '), 1);
        }
        led_tac = temp.substr(6, 8);
        state = CheckUChange;
        resetNum++;
      } else {
        timeout++;
      }
    } break;
    case CheckUChange: {
      if (qcUSts < 20) {
        qcUSts++;
        auto resp = pc->Query(addr, 02, 0x100, UNum);
        if (resp != nullptr) {
          timeUpdate = std::time(nullptr);
          timeout = 0;

          int tagChNum = 0;
          for (int index = 0; index < UNum; index++) {
            if (resp->GetBit(index)) {
              tagChNum++;
            }
          }

          if (tagChNum >= 10) {
            stateNext = CheckUChange;
            state = QueryUStatus;
          } else {
            for (int index = 0; index < UNum; index++) {
              if (resp->GetBit(index)) {  // etag changed
                auto tag = etags[index];
                if (tag != nullptr) {
                  if (version.find("4.8") == 0) {
                    auto resp1 = pc->Query(addr, 4, 0x2000 + index * 5, 5);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0), resp1->GetUint16(1),
                                  resp1->GetUint16(2), resp1->GetUint16(3),
                                  resp1->GetUint16(4));
                      SPDLOG_INFO("strip:{0} u:{1} changed to {2}", esn, index,
                                  tag->ID());
                    }

                    // query lamp state
                    resp1 = pc->Query(addr, 3, 0x100 + index, 1);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0) & 0xff);
                    }

                  } else if ((version.find("4.6") == 0)) {
                    auto resp1 = pc->Query(addr, 4, 0 + index * 4, 4);
                    if (resp1 != nullptr) {
                      tag->Update(resp1->GetUint16(0), resp1->GetUint16(1),
                                  resp1->GetUint16(2), resp1->GetUint16(3), 0);
                      SPDLOG_INFO("strip:{0} u:{1} changed to {2}", esn, index,
                                  tag->ID());
                    }
                  }
                }
              }
            }
          }

        } else {
          timeout++;
        }
      } else {
        qcUSts = 0;
        if (stripType != 4) {
          auto resp = pc->Query(addr, 04, 0x100, 12);  // query temprature
          if (resp != nullptr) {
            timeEnvUpdate = std::time(nullptr);
            for (int i = 0; i < 12; i++) {
              auto env = resp->GetUint16(i);
              if (env != envVal[i]) {
                envChg[i] = 1;
              }
              envVal[i] = env;
            }
            Invalidate();
          }
        }

        // QuerySelfStatus();
      }

    } break;

    default:
      break;
  }

  if (timeout == tryCnt + 1) {
    state = QueryESN;
    for (int i = 0; i < sizeof(envChg) / sizeof(int); i++) {
      envChg[i] = 0xffff;
    }
    Invalidate();
  }
  return rc;
}

void AssetStrip::QuerySelfStatus() {
  auto pc = dynamic_pointer_cast<PairChannel>(channel);
  auto resp = pc->Query(addr, 02, 0x140, 8);
  if (resp != nullptr) {
    self_status = "";
    for (int index = 0; index < 8; index++) {
      if (resp->GetBit(index)) {
        if (self_status.size() == 0) {
          self_status += "告警";
        }
        self_status += index == 0 ? "，通信异常" : "";
        self_status += index == 1 ? "，U位不匹配，" : "";
        self_status += index == 2 ? "，温度异常" : "";
        self_status += index == 3 ? "，EIC异常" : "";
      }
    }
    if (self_status.size() == 0) {
      self_status = "正常";
    }
  }
}

}  // namespace biz
}  // namespace xassets