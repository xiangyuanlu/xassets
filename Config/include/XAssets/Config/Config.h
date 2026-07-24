

#pragma once
#include <yaml-cpp/yaml.h>

#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
using namespace std;
namespace xassets {

namespace config {

class Config {
 public:
  static string CurrentDir();
  static string CurrentDirExec();

  void PeelFile(const string& fileName, const string& prefix,
                const string& path);
  void PeelFile(const string& fileName);

  static bool SaveYamlFile(const string& filePath, const YAML::Node& node);
  void Save();

  void FileChange();

 protected:
  bool fileChanged = false;
  string fullPath;
  YAML::Node nodeYml;
  std::mutex mtxFile;
};
}  // namespace config
}  // namespace xassets
