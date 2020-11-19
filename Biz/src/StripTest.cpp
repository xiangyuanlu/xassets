//
// Created by wuzhixi on 2020/10/27.
//
#include <XAssets/Biz/AssetsManager.h>
#include <XAssets/Biz/StripTest.h>
#include <XAssets/Util/UtilString.h>
#include <XAssets/Util/Time.h>

#include <thread>
#include <iomanip>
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
                return -2;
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
                CTime::msleep(1000);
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

        bool StripTest::CheckPort (const string& master, const string& slave) {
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

            esn = resp->GetString();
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
                    default:
                        break;
                }
            }

            uint16_t ida, idb, idc, idd;
            if (version.find("4.8") == 0) {
                auto req = channel->QueryAsync(addr, 4, 0x2000 + (u_pos-1) * 5, 5);
                if (req == nullptr) {
                    return -3;
                }
                auto resp = req->Wait(500);
                if (resp == nullptr) {
                    return -4;
                }
                ida = resp->GetUint16(0);
                idb = resp->GetUint16(1);
                idc = resp->GetUint16(2);
                idd = resp->GetUint16(3);
            } else {
                auto req = channel->QueryAsync(addr, 4, (u_pos-1) * 4, 4);
                if (req == nullptr) {
                    return -3;
                }
                auto resp = req->Wait(500);
                if (resp == nullptr) {
                    return -4;
                }
                ida = resp->GetUint16(0);
                idb = resp->GetUint16(1);
                idc = resp->GetUint16(2);
                idd = resp->GetUint16(3);
            }

            std::stringstream ss;
            ss << std::setfill('0') << std::hex << std::uppercase;
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(ida & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)((ida >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idb & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)((idb >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idc & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)((idc >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(idd & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)((idd >> 8) & 0xff));
            id = ss.str();
            return 0;
        }

        int StripTest::SetLed(const string& master, const string& slave, int addr, int u_pos, char* status) {
            if (!CheckPort(master, slave)) return -1;

            int len = 2;
            int reg =  0x0100 + u_pos -1;
            char *buf = status;
            char temp[128] = {0};
            if (u_pos == 0) {
                reg = 0x0100;
                len = 128;
                for (int i = 0; i < 64; i++) {
                    memcpy(temp+2*i, status, 2);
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

            auto setCaliValue = [&] (int caliV) {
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

            auto getCurValue = [&] (int &curValue) {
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
            int iV = (int)(value * 100) - curVale;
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
            string str = resp->Dump();
            str = str.substr(0 , 2);
            addr = atoi(str.c_str());
            return 0;
        }

        int StripTest::SetAddr(const string& master, const string& slave, int addr_old, int addr_new) {
            if (!CheckPort(master, slave)) return -1;

            char buf[2] = {0};
            buf[0] = 0x00;
            buf[1] = 0x01;
            buf[0] = (addr_new >> 8) & 0xff;
            buf[1] = (addr_new >> 0) & 0xff;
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

            char buf[2] = {0};
            buf[0] = 0xFF;
            buf[1] = 0x00;
            auto res = channel->SetAsync(addr, 0x05, 0xF001, 1, const_cast<char*>(buf), 2);
            if (res == nullptr) {
                return -2;
            }
            return 0;
        }

        int StripTest::ReadStripInfo(const string& master, const string& slave, int addr, int u_pos, string& info, int status) {
            if (!CheckPort(master, slave)) return -1;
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

            cout<<"addr:"<<addr<<" reg:"<<reg<<endl;
            cout<<"rec:"<<resp->Dump()<<endl;
            std::stringstream ss;
            ss << std::setfill('0') << std::hex << std::uppercase;
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(resp->GetUint16(0) & 0xff));
            ss << std::setw(2)
               << static_cast<unsigned>((unsigned char)((resp->GetUint16(0) >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(resp->GetUint16(1) & 0xff));
            ss << std::setw(2)
               << static_cast<unsigned>((unsigned char)((resp->GetUint16(1) >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(resp->GetUint16(2) & 0xff));
            ss << std::setw(2)
               << static_cast<unsigned>((unsigned char)((resp->GetUint16(2) >> 8) & 0xff));
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)(resp->GetUint16(3) & 0xff));
            ss << std::setw(2)
               << static_cast<unsigned>((unsigned char)((resp->GetUint16(3) >> 8) & 0xff));
            json js;
            js["id"] = ss.str();
            js["u_len"] = (resp->GetUint16(4) >> 8) & 0xff;
            js["status"] = resp->GetUint16(4) & 0xff;
            info = js.dump();
            return 0;
        }

        int StripTest::SetStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status) {
            if (!CheckPort(master, slave)) return -1;

            int len = 0;
            int reg =  0x0300;
            char buf[255] = {0};
            for (int i = 0; i < 64; i++) {
                char args[10] = {0};
                string id;
                int uLen;
                int status;
                if (i == u_pos-1) {
                    id = e_tag;
                    uLen = u_len;
                    status = bus_status;
                } else if ((i > u_pos-1) && (i < u_pos + u_len - 1)) {
                    id = "FFFFFFFFFFFFFFFF";
                    uLen = 0;
                    status = 2;
                } else {
                    id = "FFFFFFFFFFFFFFFF";
                    uLen = 1;
                    status = 1;
                }
                auto idV = std::strtoll(id.c_str(), NULL, 16);
                args[0] = (idV >> 48) & 0xff;
                args[1] = (idV >> 56) & 0xff;
                args[2] = (idV >> 32) & 0xff;
                args[3] = (idV >> 40) & 0xff;
                args[4] = (idV >> 16) & 0xff;
                args[5] = (idV >> 24) & 0xff;
                args[6] = (idV >> 0) & 0xff;
                args[7] = (idV >> 8) & 0xff;
                args[8] = uLen;
                args[9] = status;

                memcpy(buf + len, args, 10);
                len += 10;

                if (len >= 100 || i == 63) {
                    auto req = channel->SetAsync(addr, 0x10, reg, len/2, const_cast<char*>(buf), len);
                    if (req == nullptr) return -2;
                    auto res = req->Wait(500);
                    if (res == nullptr) {
                        return -2;
                    }
                    reg += len/2;
                    len = 0;
                    memset(buf, 0, 255);
                }
            }
            return 0;
        }

        int StripTest::SetUStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status) {
            if (!CheckPort(master, slave)) return -1;

            int reg =  0x0300 + (u_pos - 1) * 5;
            char args[10] = {0};

            auto idV = std::strtoll(e_tag.c_str(), NULL, 16);
            args[0] = (idV >> 48) & 0xff;
            args[1] = (idV >> 56) & 0xff;
            args[2] = (idV >> 32) & 0xff;
            args[3] = (idV >> 40) & 0xff;
            args[4] = (idV >> 16) & 0xff;
            args[5] = (idV >> 24) & 0xff;
            args[6] = (idV >> 0) & 0xff;
            args[7] = (idV >> 8) & 0xff;
            args[8] = u_len;
            args[9] = bus_status;

            auto req = channel->SetAsync(addr, 0x10, reg, 5, const_cast<char*>(args), 10);
            if (req == nullptr) return -2;
            auto res = req->Wait(500);
            if (res == nullptr) {
                return -2;
            }
            cout<<"addr:"<<addr<<" reg:"<<reg<<endl;
            cout<<"rec:"<<res->Dump()<<endl;
            return 0;
        }

        int StripTest::ReadUserTag(const string& master, const string& slave, int addr, int u_pos, string& info) {
            if (!CheckPort(master, slave)) return -1;

            char buf[5] = {0};
            buf[0] = 0x04;
            buf[1] = 0x02;
            buf[2] = u_pos;
            int i_arr[5] = {0, 240, 480, 720, 960};
            int cur_len = 0;
            for (int i=0; i<5; i++) {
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
                int i = index/240;
                int dOffset = i_arr[i];
                if (i_arr[i] != index) {
                    dOffset = i_arr[i+1];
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
    }  // namespace biz
}  // namespace xassets
