#pragma once

#include <cctype>
#include <cstdio>
#include <random>
#include <string>

namespace utils {

enum LogLevel {
  INFO,
  ERROR,
};

extern LogLevel globalLogLevel;

namespace details {

template <typename... Args>
static void logImpl(LogLevel logLevel, Args... args) {
  if (logLevel < globalLogLevel) {
    return;
  }
  // ((std::cout << args << " "), ...);
  // std::cout << std::endl;
  std::printf(args...);
}

} // namespace details

template <typename... Args>
static void logg(LogLevel logLevel, Args... args) {
  details::logImpl(logLevel, args...);
}

template <typename... Args>
static void logg(Args... args) {
  details::logImpl(INFO, args...);
}

size_t rangeRand(int min, int max);

std::string parseJsonString(const std::string& content, const std::string& key);
size_t parseJsonSize(const std::string& content, const std::string& key);

} // namespace utils
