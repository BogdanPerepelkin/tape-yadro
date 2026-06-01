#include "utils.h"

#include <string>
#include <cctype>

namespace utils {

size_t rangeRand(int min, int max) {
  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(min, max);
  return dist(gen);
}

std::string parseJsonString(const std::string& content, const std::string& key) {
  std::string search = '"' + key + '"';
  size_t pos = content.find(search);
  if (pos == std::string::npos) {
    return std::string();
  }

  pos = content.find(':', pos + search.size());
  if (pos == std::string::npos) {
    return std::string();
  }
  pos++;
  while (pos < content.size() && std::isspace(static_cast<unsigned char>(content[pos]))) {
    pos++;
  }
  if (pos >= content.size() || content[pos] != '"') {
    return std::string();
  }
  pos++;

  size_t end = pos;
  while (end < content.size() && content[end] != '"') {
    end++;
  }
  return std::string(content.substr(pos, end - pos));
}

size_t parseJsonSize(const std::string& content, const std::string& key) {
  std::string search = '"' + key + '"';
  size_t pos = content.find(search);
  if (pos == std::string::npos) {
    return 0;
  }

  pos = content.find(':', pos + search.size());
  if (pos == std::string::npos) {
    return 0;
  }
  pos++;
  while (pos < content.size() && std::isspace(static_cast<unsigned char>(content[pos]))) {
    pos++;
  }

  size_t start = pos;
  while (pos < content.size() && std::isdigit(static_cast<unsigned char>(content[pos]))) {
    pos++;
  }
  if (start == pos) {
    return 0;
  }
  return static_cast<size_t>(std::stoul(content.substr(start, pos - start)));
}

} // namespace utils
