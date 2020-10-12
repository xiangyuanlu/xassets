#include "XAssets/Web/Auth/AuthManager.h"

#include <cinatra/nlohmann_json.hpp>
#include <fstream>
#include <iostream>

#include "XAssets/Config/ConfigGlobal.h"
#include "XAssets/Util/UUID.h"

using namespace xassets::config;
using namespace nlohmann;

AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {}

AuthManager::~AuthManager() {}

bool AuthManager::Init() {
  ConfigGlobal &confGbl = ConfigGlobal::GetInstance();
  m_sAuthFile = confGbl.GetAuthPath();
  ifstream fin(m_sAuthFile.c_str());
  if (!fin) {
    return false;
  }

  json authJson;
  fin >> authJson;
  fin.close();
  try {
    for (int i = 0; i != authJson["users"].size(); i++) {
      string account = authJson["users"][i].at("account");
      string password = authJson["users"][i].at("password");
      m_mAccountMap[account] = password;
    }
  } catch (const exception &e) {
    return false;
  }

  fin.open("/tmp/auth_cache.json");

  if (fin) {
    json auth_cacheJson;
    fin >> auth_cacheJson;
    fin.close();
    try {
      for (int i = 0; i != auth_cacheJson["sessions"].size(); i++) {
        string session = auth_cacheJson["sessions"][i].at("session");
        pair<int, string> x;
        x.first = auth_cacheJson["sessions"][i].at("timestamp");
        x.second = auth_cacheJson["sessions"][i].at("account");
        m_mSessionMap[session] = x;
      }
    } catch (const exception &e) {
      return true;
    }
  }

  return true;
}

// Login 使用host，account，password
// 进行鉴权，返回session使用guid，并将session存入m_sSessionMap，后续前端使用session交互
bool AuthManager::Login(const string &host, const string &account,
                        const string &password, string &session) {
  m_mt.lock();
  if (m_mAccountMap.find(account) == m_mAccountMap.end()) {
    m_mt.unlock();
    return false;
  }
  auto passwd = m_mAccountMap[account];
  m_mt.unlock();
  if (passwd != password) {
    return false;
  }
  xassets::util::UUID::GetUUID(session);
  m_mt.lock();
  // 每次登陆，先扫描一次，清理掉过期的session
  int now = time(NULL);
  std::vector<string> delSessions;
  for (auto &iter : m_mSessionMap) {
    if (now - iter.second.first > 3600) {
      // 超时
      delSessions.push_back(iter.first);
    }
  }
  for (auto &s : delSessions) {
    m_mSessionMap.erase(s);
  }
  std::pair<int, string> x;
  x.first = now;
  x.second = account;
  m_mSessionMap[session] = x;
  cacheSession();
  m_mt.unlock();
  return true;
}

bool AuthManager::cacheSession() {
  json cacheJson;
  json arrayJson = json::array();

  for (auto &iter : m_mSessionMap) {
    json seesionJson;
    seesionJson["session"] = iter.first;
    seesionJson["timestamp"] = iter.second.first;
    seesionJson["account"] = iter.second.second;
    arrayJson.push_back(seesionJson);
  }
  cacheJson["sessions"] = arrayJson;
  ofstream os;
  os.open("/tmp/auth_cache.json", ios::out | ios::trunc);
  if (os) {
    os << cacheJson << endl;
    os.close();
  }
  return true;
}

bool AuthManager::Logout(const string &session) {
  m_mt.lock();
  m_mSessionMap.erase(session);
  cacheSession();
  m_mt.unlock();
  return true;
}

bool AuthManager::ChangePassword(const string &cookie,
                                 const string &oldPassword,
                                 const string &newPassword) {
  return true;
}

bool AuthManager::CheckAuth(const string &ip, const string &cookie) {
  return true;
}
