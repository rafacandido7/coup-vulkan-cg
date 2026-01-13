#pragma once
#include <cstdio>
#include <cstdarg>

namespace coup_log {

enum class Level { Info, Warn, Error };

inline const char* toStr(Level l) {
  switch (l) {
    case Level::Info:  return "INFO";
    case Level::Warn:  return "WARN";
    case Level::Error: return "ERROR";
  }
  return "INFO";
}

inline void write(Level lvl, const char* fmt, ...) {
  std::fprintf(stderr, "[%s] ", toStr(lvl));
  va_list args;
  va_start(args, fmt);
  std::vfprintf(stderr, fmt, args);
  va_end(args);
  std::fprintf(stderr, "\n");
}

} // namespace coup_log

#define LOGI(...) ::coup_log::write(::coup_log::Level::Info,  __VA_ARGS__)
#define LOGW(...) ::coup_log::write(::coup_log::Level::Warn,  __VA_ARGS__)
#define LOGE(...) ::coup_log::write(::coup_log::Level::Error, __VA_ARGS__)
