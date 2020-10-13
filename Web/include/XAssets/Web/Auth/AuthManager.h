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

  bool Login(const string &host, const string &account, const string &password);

  bool Logout(const string &session);

  bool ChangePassword(const string &account, const string &oldPassword,
                      const string &newPassword);

  bool GetNorthAccount(string &account, string &passwortd);
  bool SetNorthAccount(const string &passwortd);
  bool CheckNorth(const string &account, const string &passwortd);

 private:
  bool cacheSession();

 private:
  AuthManager();

  ~AuthManager();

  static AuthManager *m_pAuth;
  string m_sAuthFile;
  mutex m_mt;
  unordered_map<string, string> m_mAccountMap;
  std::pair<string, string> m_mNorthAccount;
};
