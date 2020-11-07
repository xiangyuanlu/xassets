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
//using namespace xassets::util;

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
            auto resp = channel->Query(addr, ModbusReadBytes, 0x03, 1);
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
            auto res = channel->Set(addr, 0x06, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }
            return 0;
        }

        int StripTest::ReadESN(const string& master, const string& slave, int addr, string& esn) {
            if (!CheckPort(master, slave)) return -1;
            auto resp = channel->Query(addr, ModbusReadBytes, 0x200, 10);
            if (resp == nullptr) {
                return -2;
            }
            esn = resp->GetString();
            return 0;
        }

        int StripTest::ReadInsMode(const string& master, const string& slave, int addr) {
            if (!CheckPort(master, slave)) return -1;
            auto resp = channel->Query(addr, ModbusReadBytes, 0x09, 1);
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
            auto res = channel->Set(addr, 0x06, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }
            return 0;
        }

        int StripTest::ReadUTag(const string& master, const string& slave, int addr, int u, string& id) {
            if (!CheckPort(master, slave)) return -1;
            string version;

            {
                auto resp = channel->Query(addr, ModbusReadBytes, 0x04, 1);
                if (resp == nullptr) {
                    return -2;
                }
                auto verNum = resp->GetUint16(0);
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
                auto resp = channel->Query(addr, 4, 0x2000 + (u-1) * 5, 5);
                if (resp == nullptr) {
                    return -2;
                }
                ida = resp->GetUint16(0);
                idb = resp->GetUint16(1);
                idc = resp->GetUint16(2);
                idd = resp->GetUint16(3);
            } else {
                auto resp = channel->Query(addr, 4, (u-1) * 4, 4);
                if (resp == nullptr) {
                    return -2;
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

        int StripTest::SetLed(const string& master, const string& slave, int addr, int u, char* status) {
            if (!CheckPort(master, slave)) return -1;

            int len = 2;
            char *buf = status;
            char temp[128] = {0};
            if (u == 0) {
                for (int i = 0; i < 64; i++) {
                    memcpy(temp+2*i, status, 2);
                }
                buf = temp;
            }
            auto req = channel->SetAsync(addr, 0x10, 0x0100 + u -1, 1, const_cast<char*>(buf), len);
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
            auto res = channel->Set(addr, 0x06, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }
            return 0;
        }

        int StripTest::ReadTH(const string& master, const string& slave, int addr, vector<int>& value) {
            if (!CheckPort(master, slave)) return -1;

            auto resp = channel->Query(addr, 04, 0x100, 12);  // query temprature
            if (resp != nullptr) {
                for (int i = 0; i < 12; i++) {
                    value.push_back(resp->GetUint16(i));
                }
                return 0;
            }
            return -1;
        }

        int StripTest::Cali(const string& master, const string& slave, int addr, int type, int pos, float& value) {
            if (!CheckPort(master, slave)) return -1;

            int reg = 0x0020 + pos;
            if (type == 1) {
                reg = 0x0026 + pos;
            }

            int iV = value * 100;
            char buf[4] = {0};
            buf[0] = (reg >> 8) & 0xff;
            buf[1] = (reg >> 0) & 0xff;
            buf[2] = (iV >> 8) & 0xff;
            buf[3] = (iV >> 0) & 0xff;
            auto res = channel->Set(addr, 0x06, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }

            reg = 0x100 + pos;
            if (type == 1) {
                reg = 0x106 + pos;
            }
            auto resp = channel->Query(addr, 04, reg, 1);  // query temprature
            if (resp == nullptr) {
                return -2;
            }
            value = resp->GetUint16(0);
            value = value / 100;
            return 0;
        }

        int StripTest::ReadAddr(const string& master, const string& slave, int& addr) {
            if (!CheckPort(master, slave)) return -1;

            auto res = channel->Query(0, 3, 0, 10);
            if (res == nullptr) {
                return -2;
            }

            string str = res->Dump();
            str = str.substr(0 , 2);
            addr = atoi(str.c_str());
            return 0;
        }

        int StripTest::SetAddr(const string& master, const string& slave, int addr_old, int addr_new) {
            if (!CheckPort(master, slave)) return -1;

            char buf[4] = {0};
            buf[0] = 0x00;
            buf[1] = 0x01;
            buf[2] = (addr_new >> 8) & 0xff;
            buf[3] = (addr_new >> 0) & 0xff;
            auto res = channel->Set(addr_old, 0x06, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }

            return 0;
        }

        bool StripTest::AutoAddress(const string& master, const string& slave, int addr) {
            if (!CheckPort(master, slave)) return -1;

            char buf[4] = {0};
            buf[0] = 0xF0;
            buf[1] = 0x01;
            buf[2] = 0xFF;
            buf[3] = 0x00;
            auto res = channel->Set(addr, 0x05, const_cast<char*>(buf), 4);
            if (res == nullptr) {
                return -2;
            }
            return 0;
        }

        bool StripTest::SetStripInfo(const string& master, const string& slave, int addr, int u_pos, const string& e_tag, int u_len, int bus_status) {
            if (!CheckPort(master, slave)) return -1;

            //校验e_tag



        }
    }  // namespace biz
}  // namespace xassets
