
#include <XAssets/Config/Config.h>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>

CMRC_DECLARE(yaml);
CMRC_DECLARE(misc);
namespace xassets {
namespace config {

namespace {

std::atomic<unsigned long> tempFileSequence{0};

bool WriteFileAtomically(const string& filePath, const char* data, size_t size,
                         mode_t mode) {
  string tempPath = filePath + ".tmp." + std::to_string(getpid()) + "." +
                    std::to_string(tempFileSequence.fetch_add(1));
  int fd = open(tempPath.c_str(), O_WRONLY | O_CREAT | O_EXCL, mode);
  if (fd < 0) {
    return false;
  }

  size_t written = 0;
  while (written < size) {
    ssize_t result = write(fd, data + written, size - written);
    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }
      close(fd);
      unlink(tempPath.c_str());
      return false;
    }
    if (result == 0) {
      close(fd);
      unlink(tempPath.c_str());
      return false;
    }
    written += static_cast<size_t>(result);
  }

  bool syncSuccess = fsync(fd) == 0;
  bool closeSuccess = close(fd) == 0;
  bool success = syncSuccess && closeSuccess &&
                 rename(tempPath.c_str(), filePath.c_str()) == 0;
  if (!success) {
    unlink(tempPath.c_str());
    return false;
  }

  auto separator = filePath.find_last_of('/');
  string directory =
      separator == string::npos ? "." : filePath.substr(0, separator);
  int directoryFd = open(directory.c_str(), O_RDONLY | O_DIRECTORY);
  if (directoryFd >= 0) {
    fsync(directoryFd);
    close(directoryFd);
  }
  return true;
}

}  // namespace

string Config::CurrentDir() {
  if (0 == access("/dev/i2c-5", F_OK)) {
    return "/opt/data/xassets/";
  }
  char buffer[128];
  int i;
  int rslt = readlink("/proc/self/exe", buffer, 128);
  if (rslt < 0 || (rslt >= 128)) {
    return nullptr;
  }
  buffer[rslt] = '\0';
  for (i = rslt; i >= 0; i--) {
    if (buffer[i] == '/') {
      buffer[i + 1] = '\0';
      break;
    }
  }

  return string(buffer);
}

string Config::CurrentDirExec() {
  char buffer[128];
  int i;
  int rslt = readlink("/proc/self/exe", buffer, 128);
  if (rslt < 0 || (rslt >= 128)) {
    return nullptr;
  }
  buffer[rslt] = '\0';
  for (i = rslt; i >= 0; i--) {
    if (buffer[i] == '/') {
      buffer[i + 1] = '\0';
      break;
    }
  }

  return string(buffer);
}

void Config::PeelFile(const string& fileName, const string& prefix,
                      const string& path) {
  string filePath;
  if (path.empty()) {
    filePath = CurrentDir() + "/" + fileName;
  } else {
    filePath = path + "/" + fileName;
  }
  bool fileOK = true;
  if (access(filePath.c_str(), F_OK) != 0) {
    fileOK = fileOK;
  } else {
    struct stat statbuf;
    stat(filePath.c_str(), &statbuf);
    int size = statbuf.st_size;
    if (size <= 0) {
      fileOK = false;
    }
  }
  if (fileOK == false) {
    if (prefix.compare("misc") == 0) {
      auto fs = cmrc::misc::get_filesystem();
      auto cfgMisc = fs.open("misc/" + fileName);
      int fd = open(filePath.c_str(), O_RDWR | O_CREAT,
                    (fileName.compare("udhcpc.script") == 0) ? 0770 : 0660);
      if (fd >= 0) {
        int r = write(fd, cfgMisc.cbegin(), cfgMisc.size());
        close(fd);
      }
    }
  }
}

void Config::PeelFile(const string& fileName) {
  string fullPath = CurrentDir() + "/config";
  if (access(fullPath.c_str(), F_OK) != 0) {
    // mkdir(fullPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    system(("mkdir -p " + fullPath).c_str());
  }
  fullPath += "/" + fileName;
  bool fileOK = true;
  string corruptPath;
  if (access(fullPath.c_str(), F_OK) != 0) {
    fileOK = false;
  } else {
    struct stat statbuf;
    stat(fullPath.c_str(), &statbuf);
    int size = statbuf.st_size;
    if (size <= 0) {
      fileOK = false;
    } else {
      try {
        YAML::LoadFile(fullPath);
      } catch (const YAML::Exception& exception) {
        corruptPath =
            fullPath + ".corrupt-" + std::to_string(std::time(nullptr));
        fprintf(stderr, "Invalid YAML file %s: %s; preserving as %s\n",
                fullPath.c_str(), exception.what(), corruptPath.c_str());
        if (rename(fullPath.c_str(), corruptPath.c_str()) != 0) {
          corruptPath.clear();
        }
        fileOK = false;
      }
    }
  }
  if (!fileOK) {
    auto fs = cmrc::yaml::get_filesystem();
    auto cfgYaml = fs.open("yaml/" + fileName);
    if (!WriteFileAtomically(fullPath, cfgYaml.cbegin(), cfgYaml.size(), 0660)) {
      fprintf(stderr, "Failed to restore YAML file %s\n", fullPath.c_str());
      if (!corruptPath.empty()) {
        rename(corruptPath.c_str(), fullPath.c_str());
      }
    }
  }
}
bool Config::SaveYamlFile(const string& filePath, const YAML::Node& node) {
  string yaml = YAML::Dump(node);
  yaml.push_back('\n');
  return WriteFileAtomically(filePath, yaml.data(), yaml.size(), 0660);
}
void Config::FileChange() {
  std::unique_lock<mutex> lk(mtxFile);
  fileChanged = true;
}
void Config::Save() {
  std::unique_lock<mutex> lk(mtxFile);
  if (fileChanged && SaveYamlFile(fullPath, nodeYml)) {
    fileChanged = false;
  }
}

}  // namespace config
}  // namespace xassets
