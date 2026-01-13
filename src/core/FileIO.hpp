#pragma once
#include <vector>
#include <string>
#include <fstream>

namespace fio {
inline std::vector<char> readAll(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return {};
  f.seekg(0, std::ios::end);
  size_t size = (size_t)f.tellg();
  f.seekg(0, std::ios::beg);
  std::vector<char> data(size);
  f.read(data.data(), size);
  return data;
}
}
