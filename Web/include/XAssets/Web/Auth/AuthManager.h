#pragma once
#include <mutex>
#include <unordered_map>

using namespace std;

class AuthManager {
 public:
  AuthManager(const AuthManager &) = delete;

  AuthManager &operator=(const AuthManager &) = delete;

  static AuthManager *Instance() {
    if (m_pAuth != nullptr) {
      return m_pAuth;
    }
    m_pAuth = new AuthManager();
    m_pAuth->Init();
    return m_pAuth;
  }

  bool Init();

  bool Login(const string &host, const string &account, const string &password,
             string &session);

  bool Logout(const string &session);

  bool CheckAuth(const string &ip, const string &cookie);

  bool ChangePassword(const string &session, const string &oldPassword,
                      const string &newPassword);

 private:
  bool cacheSession();

 private:
  AuthManager();

  ~AuthManager();

  static AuthManager *m_pAuth;
  string m_sAuthFile;
  mutex m_mt;
  unordered_map<string, string> m_mAccountMap;
  unordered_map<string, std::pair<int, string>> m_mSessionMap;
};
