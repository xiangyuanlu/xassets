//
// Created by wuzhixi on 2020/12/17.
//

#ifndef XBRO_USERLOG_H
#define XBRO_USERLOG_H

#include <XAssets/Config/ConfigNorth.h>
#include <XAssets/Config/ConfigWhiteList.h>
#include <spdlog/spdlog.h>

#include <cinatra.hpp>

using namespace cinatra;

struct check_m {
  bool before(request &req, response &res) { return true; }
  bool after(request &req, response &res) { return true; }
};

struct check_tx {
  bool before(request &req, response &res) {
    // string apikey = string(req.get_query_value("apikey"));
    string host = req.get_conn<cinatra::SSL>()->remote_address();
    // host = host.substr(0, host.find(":"));
    // if (!xassets::config::ConfigNorth::GetInstance().HttpAuth(apikey)) {
    //   return false;
    // }
    if (!xassets::config::ConfigWhiteList::GetInstance().WhiteListCheck(host)) {
      return false;
    }
    return true;
  }
  bool after(request &req, response &res) { return true; }
};

struct log_m {
  bool before(request &req, response &res) { return true; }

  bool after(request &req, response &res) {
    if (req.get_method() != "GET") {
      SPDLOG_LOGGER_INFO(spdlog::get("user_op"),
                         "host:{0} method:{1} url:{2} body:{3} status:{4}",
                         req.get_conn<cinatra::SSL>()->remote_address(),
                         req.get_method(), req.get_url(), req.body(),
                         res.get_status());
    }
    return true;
  }
};

struct log_update {  //针对文件上传接口，不大于body
  bool before(request &req, response &res) { return true; }

  bool after(request &req, response &res) {
    if (req.get_method() != "GET") {
      SPDLOG_LOGGER_INFO(spdlog::get("user_op"),
                         "host:{0} method:{1} url:{2} status:{4}",
                         req.get_conn<cinatra::SSL>()->remote_address(),
                         req.get_method(), req.get_url(), res.get_status());
    }
    return true;
  }
};

#endif  // XBRO_USERLOG_H
