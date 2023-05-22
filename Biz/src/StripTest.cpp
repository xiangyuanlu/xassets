//
// Created by wuzhixi on 2020/10/27.
//
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/StripTest.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Util/Time.h>

#include <thread>
#include <iostream>
#include <sstream>

using namespace xassets::util;

namespace xassets {
namespace biz {
StripTest::StripTest() {
  port1 = "";
  port2 = "";
  channel = nullptr;
  LastTestTime = 0;
}

StripTest::~StripTest() {

}

StripTest& StripTest::GetInstance() {
  static StripTest stt;
  return stt;
}

int StripTest::Start(const string& master, const string& slave) {
  //如果已经启动测试
  if (channel != nullptr && (master != port1 || slave != port2)) {
    return -3;
  }

  //检查端口是否被占用采集
  AssetsManager& asMg = AssetsManager::GetInstance();
  vector<shared_ptr<AssetStrip>> strips = asMg.GetStrips(master, slave, "true", "");
  if (strips.size() > 0) {
    return -1;
  }

  //查询AssetsManager map中是否有对应Pair
  channel = asMg.GetPairChannel(master, slave);
  if (channel == nullptr) {
    return -2;
  }
  port1 = master;
  port2 = slave;

  LastTestTime = CTime::GetSystemTimeCount();
  //启动线程定时检查是否超时关闭测试并删除
  auto tHandler = [&]() {
    this->handleTimeOut();
  };
  thread th(tHandler);
  th.detach();
  return 0;
}

void StripTest::handleTimeOut() {
  while (channel != nullptr) {
    if (CTime::GetSystemTimeCount() - LastTestTime > 600) {
      AssetsManager::GetInstance().DelPairChannel(port1, port2);
      channel = nullptr;
      port1 = "";
      port2 = "";
      break;
    }
    CTime::msleep(500);
  }
}

bool StripTest::Stop() {
  if (channel != nullptr) {
    AssetsManager::GetInstance().DelPairChannel(port1, port2);
  }
  channel = nullptr;
  port1 = "";
  port2 = "";
  return true;
}

bool StripTest::CheckPort(const string& master, const string& slave) {
  LastTestTime = CTime::GetSystemTimeCount();
  if (channel == nullptr || master != port1 || slave != port2) {
    return false;
  }
  return true;
}

int StripTest::ReadULen(const string& master, const string& slave, int addr) {
  if (!CheckPort(master, slave)) return -1;
  auto req = channel->QueryAsync(addr, ModbusReadBytes, 0x03, 1);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(800);
  if (resp == nullptr) {
    return -2;
  }
  int UNum = resp->GetUint16(0);
  if (UNum > 64) {
    UNum = 64;
  }
  return UNum;
}

int StripTest::SetULen(const string& master, const string& slave, int addr, int u_len) {
  if (!CheckPort(master, slave)) return -1;

  char buf[4] = {0};
  buf[0] = 0x00;
  buf[1] = 0x03;
  buf[2] = (u_len >> 8) & 0xff;
  buf[3] = (u_len >> 0) & 0xff;
  auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(800);
  if (resp == nullptr) {
    return -2;
  }
  return 0;
}

int StripTest::ReadESN(const string& master, const string& slave, int addr, string& esn) {
  if (!CheckPort(master, slave)) return -1;
  auto req = channel->QueryAsync(addr, ModbusReadBytes, 0x200, 10);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(800);
  if (resp == nullptr) {
    return -2;
  }

  esn = resp->GetCString();
  return 0;
}

int StripTest::ReadInsMode(const string& master, const string& slave, int addr) {
  if (!CheckPort(master, slave)) return -1;
  auto req = channel->QueryAsync(addr, ModbusReadBytes, 0x09, 1);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(800);
  if (resp == nullptr) {
    return -2;
  }
  return resp->GetUint16(0);
}

int StripTest::SetInsMode(const string& master, const string& slave, int addr, int ins_mode) {
  if (!CheckPort(master, slave)) return -1;
  char buf[4] = {0};
  buf[0] = 0x00;
  buf[1] = 0x09;
  buf[2] = 0xee;
  buf[3] = 0xee;
  if (ins_mode != 0) {
    buf[2] = 0x11;
    buf[3] = 0x11;
  }
  auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -1;
  }

  auto resp = req->Wait(800);
  if (resp == nullptr) {
    return -2;
  }
  return 0;
}

int StripTest::ReadUTag(const string& master, const string& slave, int addr, int u_pos, string& id) {
  if (!CheckPort(master, slave)) return -1;
  string version;

  {
    auto req_v = channel->QueryAsync(addr, ModbusReadBytes, 0x04, 1);
    if (req_v == nullptr) {
      return -1;
    }
    auto resp_v = req_v->Wait(500);
    if (resp_v == nullptr) {
      return -2;
    }
    auto verNum = resp_v->GetUint16(0);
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
      case 51:
        version = "5.1." + to_string(verNum & 0xff);
        break;
      default:
        break;
    }
  }

  int idLen = 4;
  uint16_t idArr[idLen];
  if (version.find("4.8") == 0 || version.find("5.1") == 0) {
    auto req = channel->QueryAsync(addr, 4, 0x2000 + (u_pos - 1) * 5, 5);
    if (req == nullptr) {
      return -3;
    }
    auto resp = req->Wait(500);
    if (resp == nullptr) {
      return -4;
    }
    for (int i = 0; i < idLen; i++) {
      idArr[i] = resp->GetUint16(i);
    }
  } else {
    auto req = channel->QueryAsync(addr, 4, (u_pos - 1) * 4, 4);
    if (req == nullptr) {
      return -3;
    }
    auto resp = req->Wait(500);
    if (resp == nullptr) {
      return -4;
    }
    for (int i = 0; i < idLen; i++) {
      idArr[i] = resp->GetUint16(i);
    }
  }

  id = UtilString::IntArrayToString(idArr, idLen);
  return 0;
}

int StripTest::SetLed(const string& master, const string& slave, int addr, int u_pos, char* status) {
  if (!CheckPort(master, slave)) return -1;

  int len = 2;
  int reg = 0x0100 + u_pos - 1;
  char* buf = status;
  char temp[128] = {0};
  if (u_pos == 0) {
    reg = 0x0100;
    len = 128;
    for (int i = 0; i < 64; i++) {
      memcpy(temp + 2 * i, status, 2);
    }
    buf = temp;
  }
  auto req = channel->SetAsync(addr, 0x10, reg, 1, const_cast<char*>(buf), len);
  if (req == nullptr) return -2;

  auto res = req->Wait(500);
  if (res == nullptr) {
    return -2;
  }
  return 0;
}

int StripTest::SetTopLed(const string& master, const string& slave, int addr, char* status) {
  if (!CheckPort(master, slave)) return -1;

  char buf[4] = {0};
  buf[0] = 0x01;
  buf[1] = 0x40;
  buf[2] = status[0];
  buf[3] = status[1];
  auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(500);
  if (resp == nullptr) {
    return -2;
  }
  return 0;
}

int StripTest::ReadTH(const string& master, const string& slave, int addr, vector<int>& value) {
  if (!CheckPort(master, slave)) return -1;

  auto req = channel->QueryAsync(addr, 04, 0x100, 12);  // query temprature
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(500);
  if (resp == nullptr) {
    return -2;
  }
  for (int i = 0; i < 12; i++) {
    value.push_back(resp->GetUint16(i));
  }
  return 0;
}

int StripTest::Cali(const string& master, const string& slave, int addr, int type, int pos, float& value) {
  if (!CheckPort(master, slave)) return -1;

  int rc;

  auto setCaliValue = [&](int caliV) {
    if (abs(caliV) > 4000) {
      return -2;
    }
    int reg = 0x0020 + pos;
    if (type == 1) {
      reg = 0x0026 + pos;
    }
    char buf[4] = {0};
    buf[0] = (reg >> 8) & 0xff;
    buf[1] = (reg >> 0) & 0xff;
    buf[2] = (abs(caliV) >> 8) & 0xff;
    buf[3] = (abs(caliV) >> 0) & 0xff;
    if (caliV < 0) {
      buf[2] ^= 0xf0;
    }

    auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(buf), 4);
    if (req == nullptr) {
      return -3;
    }
    auto resp = req->Wait(500);
    if (resp == nullptr) {
      return -4;
    }
    return 0;
  };

  auto getCurValue = [&](int& curValue) {
    int reg = 0x100 + pos;
    if (type == 1) {
      reg = 0x106 + pos;
    }
    auto req_v = channel->QueryAsync(addr, 04, reg, 1);  // query temprature
    if (req_v == nullptr) {
      return -5;
    }
    auto resp_v = req_v->Wait(500);
    if (resp_v == nullptr) {
      return -6;
    }
    curValue = resp_v->GetUint16(0);
    return 0;
  };


  //先将校准清除
  rc = setCaliValue(0);
  if (rc != 0) {
    return rc;
  }
  CTime::msleep(1000);

  //读取当前值
  int curVale;
  rc = getCurValue(curVale);
  if (rc != 0) {
    return rc;
  }

  //计算差值后重新校准
  int iV = (int) (value * 100) - curVale;
  rc = setCaliValue(iV);
  if (rc != 0) {
    return rc;
  }
  CTime::msleep(1000);


  //读取当前值，返回
  rc = getCurValue(curVale);
  if (rc != 0) {
    return rc;
  }
  value = curVale / 100;
  return 0;
}

int StripTest::ReadAddr(const string& master, const string& slave, int& addr) {
  if (!CheckPort(master, slave)) return -1;

  auto req = channel->QueryAsync(0, 3, 0, 10);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(500);
  if (resp == nullptr) {
    return -2;
  }
  char temp[1];
  resp->GetBytes(0, temp, 1);
  addr = temp[0];
  return 0;
}

int StripTest::SetAddr(const string& master, const string& slave, int addr_old, int addr_new) {
  if (!CheckPort(master, slave)) return -1;

  char buf[4] = {0};
  buf[0] = 0x00;
  buf[1] = 0x01;
  buf[2] = (addr_new >> 8) & 0xff;
  buf[3] = (addr_new >> 0) & 0xff;
  auto req = channel->QueryAsync(addr_old, 0x06, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(500);
  if (resp == nullptr) {
    return -2;
  }
  return 0;
}

int StripTest::AutoAddress(const string& master, const string& slave, int addr) {
  if (!CheckPort(master, slave)) return -1;

  char buf[4] = {0};
  buf[0] = 0xF0;
  buf[1] = 0x01;
  buf[2] = 0xFF;
  buf[3] = 0x00;
  auto req = channel->QueryAsync(addr, 0x05, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -2;
  }
  auto resp = req->Wait(2000);
  if (resp == nullptr) {
    return -3;
  }
  return 0;
}

//读取机柜信息
int StripTest::ReadStripInfo(const string& master, const string& slave, int addr, int u_pos, string& info, int status) {
  if (65 == u_pos) {
    //不需要停止采集,继续
    AssetsManager& asMg = AssetsManager::GetInstance();
    //查询AssetsManager map中是否有对应Pair
    channel = asMg.GetPairChannel(master, slave);
    if (channel == nullptr) {
      return -2;
    }
    port1 = master;
    port2 = slave;

    //条子一次只读20U,因此64U分4次读,么次读16个
    int reg = 0x0300;
    int step = 4;
    int step_len = 16;
    int cmd = 03;
    //读取真实EIC
    if (status > 0) {
      reg = 0x2000;
      cmd = 04;
    }

    int reg_realtime = 0x2000;
    int cmd_realtime = 04;
    auto status_switch = [](int sts)->string{
        string status_str = "空闲(1)";
        switch (sts) {
          case 0:
            status_str = "告警(0)";
            break;
          case 2:
            status_str = "占用(2)";
            break;
          case 3:
            status_str = "预占用(3)";
            break;
          case 4:
            status_str = "定位(4)";
            break;
          case 5:
            status_str = "上架(5)";
            break;
          case 6:
            status_str = "下架(6)";
            break;
          case 7:
            status_str = "维修(7)";
            break;
          default:
            break;
        }
      return status_str;
    };

    json jsList;

    int idLen = 4;
    uint16_t idArr[idLen];
    uint16_t idRealTimeArr[idLen];
    for (int i = 0; i < step; i++) {
      // for(int ii = 0; ii < 2; ii++) 
      auto req = channel->QueryAsync(addr, cmd, reg, 5 * step_len);
      if (req == nullptr) {
        return -2;
      }

      auto resp = req->Wait(500);
      if (resp == nullptr) {
        return -3;
      }

      auto req_realtime = channel->QueryAsync(addr, cmd_realtime, reg_realtime, 5 * step_len);
      if (req_realtime == nullptr) {
        return -2;
      }

      auto resp_realtime = req_realtime->Wait(500);
      if (resp_realtime == nullptr) {
        return -3;
      }


      //解16个信息表出来
      for (int k = 0; k < step_len; k++) {
        for (int j = 0; j < idLen; j++) {
          idArr[j] = resp->GetUint16(j + k * 5);
          idRealTimeArr[j] = resp_realtime->GetUint16(j + k * 5);
        }

        json jsu;
        jsu["index"] = 1 + i * step_len + k;
        jsu["id"] = UtilString::IntArrayToString(idArr, idLen);
        jsu["u_len"] = (resp->GetUint16(4 + k * 5) >> 8) & 0xff;
        int status_int = resp->GetUint16(4 + k * 5) & 0xff;
        jsu["status"] = status_switch(status_int);

        jsu["id_realtime"] = UtilString::IntArrayToString(idRealTimeArr, idLen);
        int status_realtime_int = resp_realtime->GetUint16(4 + k * 5) & 0xff;
        jsu["status_realtime"] = status_switch(status_realtime_int);
        jsList.push_back(jsu);
      }
      reg = reg + 5 * step_len;
      reg_realtime = reg_realtime + 5 * step_len;
    }

    json js;
    // js["data"]["list"] = jsList;
    info = jsList.dump();
    //恢复,避免对原有业务造成影响
    channel = nullptr;
    port1 = "";
    port2 = "";
  } else {
    if (!CheckPort(master, slave)) return -1;
    int reg = 0x0300 + (u_pos - 1) * 5;
    int cmd = 03;
    if (status > 0) {
      reg = 0x2000 + (u_pos - 1) * 5;
      cmd = 04;
    }
    auto req = channel->QueryAsync(addr, cmd, reg, 5);
    if (req == nullptr) {
      return -2;
    }

    auto resp = req->Wait(500);
    if (resp == nullptr) {
      return -3;
    }

    int idLen = 4;
    uint16_t idArr[idLen];
    for (int i = 0; i < idLen; i++) {
      idArr[i] = resp->GetUint16(i);
    }

    json js;
    js["id"] = UtilString::IntArrayToString(idArr, idLen);
    js["u_len"] = (resp->GetUint16(4) >> 8) & 0xff;
    js["status"] = resp->GetUint16(4) & 0xff;
    info = js.dump();
  }
  return 0;
}

//下发机柜信息表
int StripTest::SetStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status) {
  if (!CheckPort(master, slave)) return -1;

  int len = 0;
  int reg = 0x0300;
  char buf[255] = {0};
  for (int i = 0; i < 64; i++) {
    int uLen;
    int status;
    string id = "ffffffffffffffff";
    if (i == u_pos - 1) {
      id = e_tag;
      uLen = u_len;
      status = bus_status;
    } else if ((i > u_pos - 1) && (i < u_pos + u_len - 1)) {
      uLen = 0;
      status = 2;
    } else {
      uLen = 1;
      status = 1;
    }
    char args[10] = {0};
    UtilString::StringToHexIntArray(id, args, 8);

    args[8] = uLen;
    args[9] = status;

    memcpy(buf + len, args, 10);
    len += 10;

    if (port1 == "COM9" || port1 == "COM10") {
        if (len >= 50 || i == 63) {
            auto req = channel->SetAsync(addr, 0x10, reg, len / 2, const_cast<char*>(buf), len);
            if (req == nullptr) return -2;
            auto res = req->Wait(500);
            if (res == nullptr) return -3;
            reg += len / 2;
            len = 0;
            memset(buf, 0, 255);
            std::this_thread::sleep_for(5ms);
        }
    } else {
        if (len >= 100 || i == 63) {
            auto req = channel->SetAsync(addr, 0x10, reg, len / 2, const_cast<char*>(buf), len);
            if (req == nullptr) return -2;
            auto res = req->Wait(500);
            if (res == nullptr) return -3;
            reg += len / 2;
            len = 0;
            memset(buf, 0, 255);
        }
    }
  }
  return 0;
}

//设置单个U位机柜信息
int StripTest::SetUStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status) {
  if (!CheckPort(master, slave)) return -1;

  int reg = 0x0300 + (u_pos - 1) * 5;
  char args[10] = {0};
  UtilString::StringToHexIntArray(e_tag, args, 8);
  args[8] = u_len;
  args[9] = bus_status;

  auto req = channel->SetAsync(addr, 0x10, reg, 5, const_cast<char*>(args), 10);
  if (req == nullptr) return -2;
  auto res = req->Wait(500);
  if (res == nullptr) {
    return -2;
  }
  return 0;
}

//读取用户自定义标签
int StripTest::ReadUserTag(const string& master, const string& slave, int addr, int u_pos, string& info) {
  if (!CheckPort(master, slave)) return -1;

  char buf[5] = {0};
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
      return -2;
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
  return 0;
}

//设置用户自定义标签
int StripTest::SetUserTag(const string& master, const string& slave, int addr, int u_pos, string& info) {
  if (!CheckPort(master, slave)) return -1;

  auto txtBuf = info.c_str();
  int dataLen = info.size();
  char buf[255] = {0};
  int index = 0;
  int i_arr[5] = {0, 240, 480, 720, 960};
  while (index < dataLen) {
    //查询标签状态是否写入完成
    auto req_s = channel->QueryAsync(addr, ModbusReadBytes, 0x140, 1);
    if (req_s == nullptr) {
      return -1;
    }
    auto resp_s = req_s->Wait(2000);
    if (resp_s == nullptr) {
      return -2;
    }
    if (resp_s->GetUint16(0) == 0) {
      CTime::msleep(100);
      continue;
    }

    memset(buf, 0, 255);
    int sendLen = dataLen - index < 240 ? (dataLen - index) : 240;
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

    auto req = channel->QueryAsync(addr, 0x43, const_cast<char*>(buf), sendLen + 9);
    if (req == nullptr) {
      return -3;
    }
    auto res = req->Wait(4000);
    if (res == nullptr) {
      return -4;
    }
    index += sendLen;
    if (index >= 1200) {
      break;
    }
  }
  return 0;
}

int StripTest::SetDebug(const string& master,  int addr, int action) {
  if (!CheckPort(master, "")) return -1;

  char buf[4] = {0};
  buf[0] = 0x00;
  buf[1] = 0x0F;
  buf[2] = (action >> 8) & 0xff;
  buf[3] = (action >> 0) & 0xff;
  auto req = channel->QueryAsync(addr, 0x06, const_cast<char*>(buf), 4);
  if (req == nullptr) {
    return -1;
  }
  auto resp = req->Wait(500);
  if (resp == nullptr) {
    return -2;
  }

  return 0;
}

}  // namespace biz
}  // namespace xassets
