#include "tape-impl.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace tape {

TapeImpl::TapeImpl(const std::string& fileName, const std::string& configPath)
    : _configPath(configPath)
    , _fileName(fileName) {
  readConfig(_configPath.empty() ? defaultConfigPath() : _configPath);

  _file.open(_fileName, std::ios::in | std::ios::out | std::ios::binary);
  if (!_file.is_open()) {
    std::ofstream create(_fileName, std::ios::binary | std::ios::app);
    if (!create.is_open()) {
      throw std::runtime_error("Unable to open tape file: " + _fileName);
    }
    create.close();
    _file.open(_fileName, std::ios::in | std::ios::out | std::ios::binary);
    if (!_file.is_open()) {
      throw std::runtime_error("Unable to open tape file after create: " + _fileName);
    }
  }

  _buf.clear();
  _cur = 0;
}

TapeImpl::~TapeImpl() = default;

std::string TapeImpl::defaultConfigPath() {
  namespace fs = std::filesystem;
  return (fs::path(__FILE__).parent_path().parent_path() / "config.json").string();
}

void TapeImpl::readConfig(const std::string& configPath) {
  _ramSize = DEFAULT_RAM_SIZE;
  _defaultInputFile.clear();
  _defaultOutputFile.clear();

  std::ifstream configFile(configPath, std::ios::in);
  if (!configFile.is_open()) {
    return;
  }

  std::string content((std::istreambuf_iterator<char>(configFile)), std::istreambuf_iterator<char>());

  size_t parsedRam = utils::parseJsonSize(content, "ram_size");
  if (parsedRam > 0) {
    _ramSize = parsedRam;
  }
  _defaultInputFile = utils::parseJsonString(content, "input_file");
  _defaultOutputFile = utils::parseJsonString(content, "output_file");
}

size_t TapeImpl::seekOn(size_t pivot) {
  _file.clear();
  _file.seekg(static_cast<std::streamoff>(pivot) * sizeof(ll), std::ios::beg);
  if (!_file) {
    throw std::runtime_error("Tape seek failed");
  }

  _buf.clear();
  _cur = pivot;
  ll value;
  size_t size = 0;
  for (size_t i = 0; i < _ramSize; ++i) {
    if (!_file.read(reinterpret_cast<char*>(&value), sizeof(value))) {
      break;
    }
    size++;
    _buf.push_back(value);
  }
  return size;
}

void TapeImpl::load2Disk() {
  _file.clear();
  _file.seekp(static_cast<std::streamoff>(_cur) * sizeof(ll), std::ios::beg);
  if (!_file) {
    throw std::runtime_error("Tape seek failed for write");
  }

  for (ll value : _buf) {
    _file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    if (!_file) {
      throw std::runtime_error("Tape write failed");
    }
  }
  _file.flush();
}

Buffer& TapeImpl::buffer() {
  return _buf;
}

size_t TapeImpl::getRamSize() const {
  return _ramSize;
}

size_t& TapeImpl::pivot() {
  return _cur;
}

const std::string& TapeImpl::defaultInputFile() const {
  return _defaultInputFile;
}

const std::string& TapeImpl::defaultOutputFile() const {
  return _defaultOutputFile;
}

} // namespace tape
