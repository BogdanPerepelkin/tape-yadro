#pragma once

#include "tape.h"
#include "utils.h"

#include <fstream>
#include <string>

namespace tape {

constexpr size_t DEFAULT_RAM_SIZE = 5;

class TapeImpl : public Tape {
public:
  TapeImpl(const std::string& fileName, const std::string& configPath);
  ~TapeImpl() override;

  size_t seekOn(size_t pivot) override;
  void load2Disk() override;
  Buffer& buffer() override;
  size_t getRamSize() const override;
  size_t& pivot() override;
  const std::string& defaultInputFile() const override;
  const std::string& defaultOutputFile() const override;

private:
  static std::string defaultConfigPath();
  void readConfig(const std::string& configPath);

  std::fstream _file;
  TapeBuf _buf;
  size_t _cur = 0;
  size_t _ramSize = DEFAULT_RAM_SIZE;
  std::string _defaultInputFile;
  std::string _defaultOutputFile;
  std::string _configPath;
  std::string _fileName;
};

} // namespace tape
