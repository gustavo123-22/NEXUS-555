#pragma once

#include <cstdint>
#include <string>
#include <utility>

#ifdef __XSDK__
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#endif

namespace cache_storage {
inline const std::string& preferredDirectory() {
  static const std::string path = "hdd:/Cache/NEXUS-555/";
  return path;
}

// The caller supplies a probe so volume selection can be tested without Xbox hardware.
template <typename Prepare>
inline std::string chooseDirectory(const std::string& appDirectory, Prepare&& prepare) {
  const std::string& preferred = preferredDirectory();
  return std::forward<Prepare>(prepare)(preferred) ? preferred : appDirectory;
}

#ifdef __XSDK__
inline bool ensureDirectory(const char* path) {
  struct stat info{};
  if (stat(path, &info) == 0) return S_ISDIR(info.st_mode);
  if (mkdir(path, 0777) == 0) return true;
  return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

inline bool hasSpace(const std::string& path) {
  constexpr uint64_t cacheCapacity = 680ULL << 20;  // 200 MiB thumbnails + 480 MiB media ring.
  constexpr uint64_t reserve = 32ULL << 20;
  struct statvfs info{};
  if (statvfs(path.c_str(), &info) != 0 || info.f_bavail == 0 || info.f_frsize == 0) return false;
  const uint64_t blocks = static_cast<uint64_t>(info.f_bavail);
  const uint64_t blockSize = static_cast<uint64_t>(info.f_frsize);
  const uint64_t available = blocks > UINT64_MAX / blockSize ? UINT64_MAX : blocks * blockSize;
  return available >= cacheCapacity + reserve;
}

inline bool writableProbe(const std::string& directory) {
  static unsigned sequence = 0;
  for (unsigned attempt = 0; attempt < 3; ++attempt) {
    const std::string probe = directory + ".nexus-cache-probe-" + std::to_string(sequence++);
    const int fd = open(probe.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) {
      if (errno == EEXIST) continue;
      return false;
    }
    const char marker = 'N';
    bool ok = write(fd, &marker, 1) == 1;
    if (close(fd) != 0) ok = false;
    if (unlink(probe.c_str()) != 0) ok = false;
    return ok;
  }
  return false;
}

inline bool prepareHddDirectory(const std::string& directory) {
  if (!ensureDirectory("hdd:/Cache") || !ensureDirectory("hdd:/Cache/NEXUS-555")) return false;
  return hasSpace(directory) && writableProbe(directory);
}
#endif

inline std::string selectDirectory(const std::string& appDirectory) {
#ifdef __XSDK__
  return chooseDirectory(appDirectory, prepareHddDirectory);
#else
  return appDirectory;
#endif
}
}  // namespace cache_storage
