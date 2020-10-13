#include "XAssets/Web/Auth/AuthManager.h"

#include <cinatra/nlohmann_json.hpp>
#include <fstream>
#include <iostream>

#include "XAssets/Config/ConfigGlobal.h"

using namespace xassets::config;
using namespace nlohmann;

AuthManager *AuthManager::m_pAuth = nullptr;

AuthManager::AuthManager() {}

AuthManager::~AuthManager() {}

bool AuthManager::Init() {
  m_mAccountMap.clear();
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
    m_mNorthAccount.first = authJson["north"]["account"];
    m_mNorthAccount.second = authJson["north"]["password"];

  } catch (const exception &e) {
    return false;
  }

  return true;
}

// Login 使用host，account，password
bool AuthManager::Login(const string &host, const string &account,
                        const string &password) {
  m_mt.lock();
  do {
    if (m_mAccountMap.find(account) == m_mAccountMap.end()) {
      break;
    }
    auto passwd = m_mAccountMap[account];
    if (passwd != password) {
      break;
    }
    m_mt.unlock();
    return true;
  } while (false);

  m_mt.unlock();
  return false;
}

bool AuthManager::ChangePassword(const string &account,
                                 const string &oldPassword,
                                 const string &newPassword) {
  ifstream fi(m_sAuthFile.c_str());
  if (!fi) {
    return false;
  }

  json authJson;
  fi >> authJson;
  fi.close();
  try {
    for (int i = 0; i != authJson["users"].size(); i++) {
      string user = authJson["users"][i].at("account");
      string password = authJson["users"][i].at("password");
      if (user != account || oldPassword != password) {
        continue;
      }
      authJson["users"][i]["password"] = newPassword;
      m_mAccountMap[account] = newPassword;
      ofstream of(m_sAuthFile.c_str(), ios::out | ios::trunc);
      if (of) {
        of << authJson;
        of.close();
        return true;
      }
    }
  } catch (const exception &e) {
    return false;
  }
  return false;
}

bool AuthManager::GetNorthAccount(string &account, string &passwortd) {
  account = m_mNorthAccount.first;
  passwortd = m_mNorthAccount.second;
  return true;
}

bool AuthManager::SetNorthAccount(const string &passwortd) {
  ifstream fi(m_sAuthFile.c_str());
  if (!fi) {
    return false;
  }

  json authJson;
  fi >> authJson;
  fi.close();
  try {
    authJson["north"]["password"] = passwortd;
    m_mNorthAccount.second = passwortd;
    ofstream of(m_sAuthFile.c_str(), ios::out | ios::trunc);
    if (of) {
      of << authJson;
      of.close();
      return true;
    }
  } catch (const exception &e) {
    return false;
  }
  return false;
}

bool AuthManager::CheckNorth(const string &account, const string &passwortd) {
  if (m_mNorthAccount.first == account && m_mNorthAccount.second == passwortd) {
    return true;
  }
  return false;
}