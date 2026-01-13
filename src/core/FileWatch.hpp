#pragma once
#include <string>
#include <unordered_map>
#include <filesystem>

namespace fwatch {

namespace fs = std::filesystem;

struct Watcher {
  std::unordered_map<std::string, fs::file_time_type> times;

  bool changed(const std::string& path) {
    if (!fs::exists(path)) return false;

    auto t = fs::last_write_time(path);
    auto it = times.find(path);

    if (it == times.end() || it->second != t) {
      times[path] = t;
      return true;
    }
    return false;
  }
};

}