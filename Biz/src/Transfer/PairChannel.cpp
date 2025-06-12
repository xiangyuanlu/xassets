

#include <XAssets/Biz/Transfer/PairChannel.h>
#include <XAssets/Biz/Transfer/PortManager.h>
#include <XAssets/Biz/Transfer/Request.h>
#include <XAssets/Config/ConfigPort.h>
#include <XAssets/Util/CRC16.h>
#include <spdlog/spdlog.h>

#include <array>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace xassets::config;
using namespace std;
using defer = std::shared_ptr<void>;
namespace xassets {
namespace biz {
namespace transfer {

static const int SYNC_TIMEOUT = 1000;
PairChannel::PairChannel(const string &master, const string &slave) {
  for (int i = 0; i < 256; i++) {
    portNice[i] = 0;
  }
  port1 = master;
  port2 = slave;

  SPDLOG_INFO("PairChannel construct master:{0} slave:{1} ", master, slave);
  int id1 = -1;
  int id2 = -1;
  running = true;
  reqRealtime = nullptr;
  if (master != "") {
    auto pt = PortManager::GetInstance().GetPort(master);

    serialPorts[0] = std::get<0>(pt);
    id1 = std::get<1>(pt);
    thread trdMaster([this](){
      this->recvLoop(0);
    });
    vcTrdHandle.push_back(std::move(trdMaster));
    
  }
  if (slave != "") {
    auto pt = PortManager::GetInstance().GetPort(slave);

    serialPorts[1] = std::get<0>(pt);
    id2 = std::get<1>(pt);
    thread trdSlave( [this](){
      this->recvLoop(1);
    });
    vcTrdHandle.push_back(std::move(trdSlave));
    
  }
  if (id2 < 0) {
    id2 = id1;
  }

  if (id2 < id1) {
    id = std::to_string(id2 + 1) + "-" + std::to_string(id1 + 1);
  } else {
    id = std::to_string(id1 + 1) + "-" + std::to_string(id2 + 1);
  }

  thread trdWork([this](){
    this->workLoop();
  });
  vcTrdHandle.push_back(std::move(trdWork));


  thread trdPeriod( [this](){
    this->workPeriod();
  });
  vcTrdHandle.push_back(std::move(trdPeriod));
 
}

PairChannel::~PairChannel() {
  SPDLOG_INFO("PairChannel distruct ID:{0} ", ID());
  running=false;
  for (auto & thrd : vcTrdHandle) {
    if(thrd.joinable()){
      thrd.join();
    }
  }
}

int PairChannel::Start() {
  if (false ==  port_is_open) {
    for (int i = 0; i < 2; i++) {
      if (serialPorts[i] != nullptr) {
        serialPorts[i]->SetBaudRate(9600);
        serialPorts[i]->Open();
      }
    }
  }

  for(int i = 0; i < 256;i++){
    reqs[i] = nullptr;
  }

  port_is_open = true;
  return 0;
}

int PairChannel ::Stop() {
    running=false;

  if (port_is_open) {
    port_is_open = false;
    for (int i = 0; i < 2; i++) {
      if (serialPorts[i] != nullptr) {
        serialPorts[i]->Close();
      }
    }
  }
  return 0;
}
string PairChannel::ID() { return id; }

int PairChannel::Match(const string &com1, const string &com2) {
  SPDLOG_INFO("PairChannel match port1:{0} port2:{1}  com1:{2} com2:{3}",port1,port2,com1,com2);
  if(com2 == port1) return 1;
  if(com1 == port2) return 1;

  if (com2 == "") {
    if (port1 == com1) return 0;  // match
    return 2;                     // dismatch
  }
  if ((port1 == com1) && (port2 == com2)) return 0;
  // if ((port1 == com2) && (port2 == com1)) return 0;

  if (port1 == com1) return 1;  // has party
  if (port1 == com2) return 1;
  if (port2 == com1) return 1;
  if (port2 == com2) return 1;
  return 2;
}

tuple<string, string, string> PairChannel::PortInfo() {
  return {port1, port2, ""};
}

shared_ptr<Request> PairChannel::getReq(int addr) {
  std::unique_lock<mutex> lk(mtxAllReqs);

  if (addr < 0 || addr >= 256) return nullptr;

  return reqs[addr];
}

int PairChannel::setReq(int addr, shared_ptr<Request> req) {
  std::unique_lock<mutex> lk(mtxAllReqs);

  if (addr < 0 || addr >= 256) return 1;
  // if (nullptr == req) return -2;

  reqs[addr] = nullptr;
  reqs[addr] = req;
  return 0;
}

    //该注释是recvloop函数内的分支处理,暂不考虑length <0 的处理,不存在拆包粘包操作
    // if (length <= 0) {
    //   if (disposed.load()) {
    //     return;
    //   }
    //   if (frmLen >= 5) {
    //     auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen - 2);

    //     if ((frm[frmLen - 2] == (char)(crc & 0xff)) &&
    //         (frm[frmLen - 1] == (char)((crc >> 8) & 0xff))) {
    //       auto req = getReq(frm[0]);
    //       if (req != nullptr) {
    //         req->Ack(frm, frmLen);
    //       }
    //       auto req0 = getReq(0);
    //       if (req0 != nullptr) {
    //         req0->Ack(frm, frmLen);
    //         setReq(0, nullptr);
    //       }
    //     }
    //   }
    //   frmLen = 0;
    //   continue;
    // }

void PairChannel::recvLoop(int index) {
  char buffer[128];
  char frm[256];
  int frmLen = 0;
  int lenExpect = 0;

  auto f_trace_pkg = [&](int pos){
    if("COM9" != port1)
      return;
    std::array<char, 256> rh;
    rh.fill(0);
    std::memcpy(rh.data(), frm, frmLen);
    if(spdlog::default_logger()->level() <= spdlog::level::trace){
        SPDLOG_TRACE("RX {0} port recv pos:{1} expectlen:{2} frmlen:{3} frm:{4:n}",
          index ? port2 : port1,pos, lenExpect, frmLen, spdlog::to_hex(std::begin(rh), std::begin(rh) + frmLen));
    }else if (2 != pos && spdlog::default_logger()->level() == spdlog::level::debug){
        SPDLOG_DEBUG("RX {0} port recv pos:{1} expectlen:{2} frmlen:{3} frm:{4:n}",
          index ? port2 : port1,pos, lenExpect, frmLen, spdlog::to_hex(std::begin(rh), std::begin(rh) + frmLen));
    }
  };

  auto resetIter = [&]() {
    frmLen = 0;
    lenExpect = 0;
    std::memset(frm,0, 256);
  };

  while (running) {
    if (false == port_is_open || nullptr == serialPorts[index]) {
      SPDLOG_ERROR("in recvloop serial port id:{0} idx:{1} port_is_open:{2} no open or null",  ID(),index, port_is_open);
      std::this_thread::sleep_for(10ms);
      continue;
    }
    memset(buffer, 0, 128);
    int length = serialPorts[index]->Read(buffer, 128);
    if (workPortIndex != index) continue;
    if (running==false) {
      return;
    }

    //if timeout, check & drop
    if(length <= 0){
      SPDLOG_TRACE("RX {0} read timetout, drop pkg next line", index ? port2 : port1);
      f_trace_pkg(1);
      resetIter();
    }

    //收到一包数据,重新处理
    int find_frame = 0;
    //已收到的包 + 新收到的包大于期待包
    if((0 != lenExpect) && (frmLen + length > lenExpect)){
      resetIter();
    }
    for (int i = 0; i < length; i++) {
      frm[frmLen++] = buffer[i];
      f_trace_pkg(2);

      if (frmLen >= sizeof(frm)) {
        resetIter();
        break;  //整包丢弃,尽快修正
      }

      if (frmLen < 5) continue;

      if ((frm[1] <= 4) || (frm[1] == 0x41) || (frm[1] == 0x43)) {  //功能码为  1,2,3,4 或则 为0x41
        lenExpect = (unsigned char)frm[2] + 5;
        if (lenExpect == frmLen) {  //数据长度满足
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            resetIter();
            break;  //非法的,就整个包都不要了
          }
        }else if(lenExpect < frmLen ){   //数据已经非法了,就不要再累积错误了,实用于包前部有多余的数据
          SPDLOG_ERROR("frm is illegal,frmLen bigger than len want,len_want:{0} len_real:{1}, discard", frm[2]+5, frmLen);
          resetIter();
          break;
         }
      } else if (frm[1] <= 0x10) {  // 0x05 0x06 0x10
        if (frmLen == 8) {
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            frmLen = 0;
          }
        }
      } else if (frm[1] & 0x80) {  //异常功能码
        if (frmLen == 5) {
          auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
          if (crc == 0) {
            find_frame = 1;
          } else {
            find_frame = 0;
            resetIter();
            break;  //异常功能,整包丢弃,尽快恢复
          }
        }
      }

      if (find_frame) {
        find_frame = 0;
        f_trace_pkg(3);
        //com addr fun    ret = add << 9 | cmd << 1 | com;
        auto req = getReq(frm[0]);
        if(nullptr == req) {
          req = getReq(0);
          if (nullptr != req) {
            req->Ack(frm, frmLen);
            setReq(0, nullptr);
          } else {
            SPDLOG_ERROR("addr:{0} channel:{1} get req add and 0 failed",  (int)frm[0], index);
          }
        }else{
          if(frm[1] != req->FuncCode()){
            SPDLOG_ERROR("req_add:{0} req_fun:{1} fun missmatch", req->Address(), req->FuncCode());
          }
          req->Ack(frm, frmLen);
          setReq(frm[0], nullptr);
        }
        resetIter();
        //从frm中匹配到完整的数据包后,丢弃余下的数据,不考虑粘包s
        break;
      }
    }
  }
}

void PairChannel::workLoop() {

  while (running) 
   {
       std::shared_ptr<Request> req = nullptr;
       int ch_idx = 0;
      {
        absl::MutexLock lk(&mutex_hig);
        // SPDLOG_DEBUG("workloop hig.size:{0}", prio_hig.size());
        if (!prio_hig.empty()) {
          ReqChannel req_chl = prio_hig.front();
          auto req_w = req_chl.req;
          if(! req_w.expired() ) {
            req = req_w.lock();
            ch_idx = req_chl.idx;
          }
          prio_hig.pop();
        }
      }

      if (req == nullptr) {
        absl::MutexLock lk(&mutex_low);
        if (!prio_low.empty()) {
          ReqChannel req_chl = prio_low.front();
          auto req_w = req_chl.req;
          if(! req_w.expired() ) {
            req = req_w.lock();
            ch_idx = req_chl.idx;
          }else{
            // SPDLOG_DEBUG("workloop get req exp");
          }
          prio_low.pop();
        }
      }

      if(nullptr != req){
        if (running==false) {
          return;
        }
        int addr = req->frm[0];
        // SPDLOG_DEBUG("req addr:{0}", addr);
        // if (portNice[addr] < 0 && (serialPorts[1] != nullptr)) {
        //   workPortIndex = 1;
        // } else {
        //   workPortIndex = 0;
        // }
        if (spdlog::default_logger()->level() <= spdlog::level::debug) {
          std::array<char, 256> hex;
          std::memcpy(hex.data(), req->frm, req->frmLen);
          SPDLOG_DEBUG("TX {0} name:{1} {2:n}", ch_idx ? port2 : port1, port1 + "-" + port2, spdlog::to_hex(std::begin(hex), std::begin(hex) + req->frmLen));
        }

        int tWait = 600;
        if (req->frm[1] == 0x43) {
          if (req->frm[3] == 0x02) {  // read custom info
            tWait = 3000;
          }
          // else {
          //   tWait = 200 + ((req->frmLen) << 2);
          // }
        }
        if (running==false) {
          return;
        }
        workPortIndex = ch_idx;
        if(nullptr == serialPorts[ch_idx]){
            SPDLOG_ERROR("serialPorts ID {0} ch_idx:{1} is null", ID(), ch_idx);
            continue;
        }
        serialPorts[ch_idx]->Write(req->frm, req->frmLen);
        req->notif_tx.Notify();
        // SPDLOG_DEBUG(">>>>> 02 after notify running:{0} twait:{1} addr:{2} ch_idx:{3}", running, tWait, addr, ch_idx);
        // setReq(req->Address(), req);
        // if (running==false) {
        //   return;
        // }

        // {
        //   absl::MutexLock lk(&mutex_reqs);
        //   req_all[addr] = req;
        // }
        int save_ret = setReq(req->Address(), req);
        req->Wait(tWait);
      }
    if (running==false) {
      return;
    }
    std::this_thread::sleep_for(20ms);
  }
}


void PairChannel::workPeriod() {
  while (running) {
    //release lstMtx before sleep
    {
      unique_lock<mutex> lk(lstMtx);
      if (lstPeriod.empty() == false) {
        auto tran = lstPeriod.front();
        lstPeriod.pop_front();

        if (auto stran = tran.lock()) {
          stran->DO();
          lstPeriod.push_back(tran);
        }
      }
    }
    if (false == running) {
      return;
    }
    if (0 == access("/dev/i2c-5", F_OK)) {
      std::this_thread::sleep_for(45ms);
    }
    std::this_thread::sleep_for(15ms);
  }
}

shared_ptr<Request> PairChannel::QuerySync(int addr, int cmd, int reg, int num){
  int chn = (addr & 0xFFFFFF00) >> 8;
  char reqadd = addr & 0x000000FF;
  auto req = make_shared<Request>(addr, cmd, reg, num);
  absl::MutexLock lk(&mutex_low);
  ReqChannel rqch ={chn, req};
  prio_low.push(rqch);
  return req;
}

shared_ptr<Request> PairChannel::SetSync(int addr, int cmd, char* args, int len){
  int chn = (addr & 0xFFFFFF00) >> 8;
  char reqadd = addr & 0x000000FF;
  auto req = make_shared<Request>(reqadd, cmd, const_cast<char *>(args), len);
  absl::MutexLock lk(&mutex_hig);
  ReqChannel rqch ={chn, req};
  prio_hig.push(rqch);
  return req;
}

shared_ptr<Response> PairChannel::Query(int addr, int cmd, int reg, int num) {
  auto req = QuerySync(addr, cmd, reg, num);
  auto rsp = req->Wait(SYNC_TIMEOUT);
  return rsp;
}

shared_ptr<Request> PairChannel::QueryAsync(int addr, int cmd, int reg, int num) {
  int chn = (addr & 0xFFFFFF00) >> 8;
  char reqadd = addr & 0x000000FF;
  auto req = make_shared<Request>(reqadd, cmd, reg, num);
  absl::MutexLock lk(&mutex_hig);
  ReqChannel rqch ={chn, req};
  prio_hig.push(rqch);

  return req;
}

shared_ptr<Request> PairChannel::QueryAsync(int addr, int cmd, char *args, int len) {
  int chn = (addr & 0xFFFFFF00) >> 8;
  char reqadd = addr & 0x000000FF;
  auto req = make_shared<Request>(reqadd, cmd, const_cast<char *>(args), len);
  absl::MutexLock lk(&mutex_hig);
  ReqChannel rqch ={chn, req};
  prio_hig.push(rqch);
  return req;
}

shared_ptr<Response> PairChannel::Set(int addr, int cmd, char *args, int len) {
  auto req = SetSync(addr, cmd, const_cast<char *>(args), len);
  auto rsp = req->Wait(SYNC_TIMEOUT);
  return rsp;
}

shared_ptr<Request> PairChannel::SetAsync(int addr, int cmd, int reg, int num,
                                          const char *buffer, int len) {
  int chn = (addr & 0xFFFFFF00) >> 8;
  char reqadd = addr & 0x000000FF;
  auto req = make_shared<Request>(reqadd, cmd, reg, num, buffer, len);
  absl::MutexLock lk(&mutex_hig);
  ReqChannel rqch ={chn, req};
  prio_hig.push(rqch);
  return req;
}

void PairChannel::AddPeriod(weak_ptr<Transaction> trans) {
  unique_lock<mutex> lk(lstMtx);
  lstPeriod.push_back(trans);
}
void PairChannel::RemovePeriod(weak_ptr<Transaction> trans) {
  // unique_lock<mutex> lk(lstMtx);
  // lstPeriod.remove(trans);
}
void PairChannel::ReOpenPort() {
  for (int i = 0; i < 2; i++) {
    if (serialPorts[i] != nullptr) {
      serialPorts[i]->Close();
      std::this_thread::sleep_for(50ms);
      serialPorts[i]->SetBaudRate(9600);
      serialPorts[i]->Open();
    }
  }
}

//back for v2.3.30 for compare 2025-06-11
// void PairChannel::recvLoop(int index) {
//   char buffer[128];
//   char frm[256];
//   int frmLen = 0;
//   int lenExpect = 0;

//   while (running) {
//     if (false == port_is_open || nullptr == serialPorts[index]) {
//       SPDLOG_ERROR("in recvloop serial port id:{0} idx:{1} port_is_open:{2} no open or null",  ID(),index, port_is_open);
//       std::this_thread::sleep_for(10ms);
//       continue;
//     }
//     memset(buffer, 0, 128);
//     int length = serialPorts[index]->Read(buffer, 128);
//     // if (length > 0) {
//     //   std::array<char, 256> hex;
//     //   std::memcpy(hex.data(), buffer, length);
//     //   SPDLOG_TRACE(
//     //       " <<<<<< RX {0} name:{1} workidx:{2} len:{3} {4:n}", index ? port2 : port1, port1 + "-" + port2, workPortIndex, length,
//     //       spdlog::to_hex(std::begin(hex), std::begin(hex) + length));
//     // }

//     if (workPortIndex != index) continue;

//     if (running==false) {
//       return;
//     }

//     // if (length > 0 &&  spdlog::default_logger()->level() <= spdlog::level::trace) {
//     //   std::array<char, 256> hex;

//     //   std::memcpy(hex.data(), buffer, length);

//     //   SPDLOG_TRACE(
//     //       "RX buffer pre decode {0} rcvLen:{1} frmLen:{2} {3:n}",workPortIndex ? port2 : port1, length,frmLen,
//     //       spdlog::to_hex(std::begin(hex), std::begin(hex) + length));
//     // }
//     auto resetIter = [&]() {
//       frmLen = 0;
//       lenExpect = 0;
//     };
//     //收到一包数据,重新处理
//     int find_frame = 0;
//     //已收到的包 + 新收到的包大于期待包
//     if((0 != lenExpect) && (frmLen + length > lenExpect)){
//       resetIter();
//     }
//     for (int i = 0; i < length; i++) {
//       frm[frmLen++] = buffer[i];
//       if (frmLen >= sizeof(frm)) {
//         resetIter();
//         break;  //整包丢弃,尽快修正
//       }

//       if (frmLen < 5) continue;

//       if ((frm[1] <= 4) || (frm[1] == 0x41) || (frm[1] == 0x43)) {  //功能码为  1,2,3,4 或则 为0x41
//         lenExpect = (unsigned char)frm[2] + 5;
//         if (lenExpect == frmLen) {  //数据长度满足
//           auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
//           if (crc == 0) {
//             find_frame = 1;
//           } else {
//             find_frame = 0;
//             resetIter();
//             break;  //非法的,就整个包都不要了
//           }
//         }else if(lenExpect < frmLen ){   //数据已经非法了,就不要再累积错误了,实用于包前部有多余的数据
//           SPDLOG_ERROR("frm is illegal,frmLen bigger than len want,len_want:{0} len_real:{1}, discard", frm[2]+5, frmLen);
//           resetIter();
//           break;
//          }
//       } else if (frm[1] <= 0x10) {  // 0x05 0x06 0x10

//         if (frmLen == 8) {
//           auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
//           if (crc == 0) {
//             find_frame = 1;
//           } else {
//             find_frame = 0;
//             frmLen = 0;
//           }
//         }

//       } else if (frm[1] & 0x80) {  //异常功能码

//         if (frmLen == 5) {
//           auto crc = util::CRC16::ComputeCRC((const uint8_t *)(frm), frmLen);
//           if (crc == 0) {
//             find_frame = 1;
//           } else {
//             find_frame = 0;
//             resetIter();
//             break;  //异常功能,整包丢弃,尽快恢复
//           }
//         }
//       }

//       if (find_frame) {
//         find_frame = 0;
//         if (spdlog::default_logger()->level() <= spdlog::level::trace) {
//           std::array<char, 256> hex;

//           std::memcpy(hex.data(), frm, frmLen);

//           SPDLOG_DEBUG(
//               "RX {0} {1:n}", index ? port2 : port1,
//               spdlog::to_hex(std::begin(hex), std::begin(hex) + frmLen));
//         }
//         //com addr fun    ret = add << 9 | cmd << 1 | com;
//         auto req = getReq(frm[0]);
//         if(nullptr == req) {
//           req = getReq(0);
//           if (nullptr != req) {
//             req->Ack(frm, frmLen);
//             setReq(0, nullptr);
//           } else {
//             SPDLOG_ERROR("addr:{0} channel:{1} get req add and 0 failed",  (int)frm[0], index);
//           }
//         }else{
//           if(frm[1] != req->FuncCode()){
//             SPDLOG_ERROR("req_add:{0} req_fun:{1} fun missmatch", req->Address(), req->FuncCode());
//           }
//           req->Ack(frm, frmLen);
//           setReq(frm[0], nullptr);
//         }
//         //找到对应的request
//         // shared_ptr<Request>req = nullptr;
//         // shared_ptr<Request>req0 = nullptr;
//         // {
//         //   absl::MutexLock lk(&mutex_reqs);
//         //   auto w_req = req_all[frm[0]];
//         //   if(!w_req.expired()){
//         //     auto req = w_req.lock();
//         //     if(nullptr != req){
//         //     req->Ack(frm, frmLen);
//         //     SPDLOG_ERROR("ack 01 :{0}", (index ? port2 : port1));
//         //     }else{
//         //       SPDLOG_ERROR("req_all get req null add:{0}", frm[0]);
//         //     }
//         //   }
//         //   if(nullptr == req){
//         //   auto w_req0 = req_all[0];
//         //   if(!w_req0.expired()){
//         //     auto req = w_req0.lock();
//         //     if(nullptr != req){
//         //     req->Ack(frm, frmLen);
//         //     SPDLOG_ERROR("ack 02 :{0}", (index ? port2 : port1));
//         //     }else{
//         //       SPDLOG_ERROR("req_all get req null add:0");
//         //     }
//         //   }
//         //   }
//         // }
//         resetIter();
//         //从frm中匹配到完整的数据包后,丢弃余下的数据,不考虑粘包s
//         break;
//       }
//     }
//   }
// }

}  // namespace transfer
}  // namespace biz
}  // namespace xassets
