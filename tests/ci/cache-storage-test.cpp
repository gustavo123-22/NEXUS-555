#include "cache_storage.hpp"

#include <cstdio>
#include <string>

namespace {
struct VolumeProbe {
  bool directory = true;
  bool space = true;
  bool writable = true;
  bool operator()(const std::string& path) const {
    return path == cache_storage::preferredDirectory() && directory && space && writable;
  }
};

bool check(bool condition, const char* name) {
  if (condition) return true;
  std::fprintf(stderr, "FAIL %s\n", name);
  return false;
}
}  // namespace

int main() {
  bool ok = true;
  ok &= check(cache_storage::chooseDirectory("", VolumeProbe{}) == "hdd:/Cache/NEXUS-555/",
              "usable HDD selected for USB launch with game: fallback");
  ok &= check(cache_storage::chooseDirectory("", VolumeProbe{false, true, true}) == "",
              "missing HDD preserves empty game: app directory");
  ok &= check(cache_storage::chooseDirectory("assets/", VolumeProbe{true, false, true}) == "assets/",
              "low HDD space preserves configured app directory");
  ok &= check(cache_storage::chooseDirectory("assets/", VolumeProbe{true, true, false}) == "assets/",
              "read-only HDD preserves configured app directory");
  ok &= check(cache_storage::chooseDirectory("usb:/Apps/NEXUS/", VolumeProbe{false, false, false}) ==
                  "usb:/Apps/NEXUS/",
              "fallback leaves existing USB app data path unchanged");
  return ok ? 0 : 1;
}
