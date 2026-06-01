#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace tape {

using ll = int32_t;
using TapeBuf = std::vector<ll>;
using Buffer = TapeBuf;

/**
 * Tape - sequential tape file abstraction.
 */
class Tape {
public:
  enum Sides : ll {
    Left,
    Right,
  };

  Tape() = default;
  virtual ~Tape();
  Tape(const Tape&) = delete;
  Tape(Tape&&) = delete;
  Tape& operator=(const Tape&) = delete;
  Tape& operator=(Tape&&) = delete;

  /**
   * read config with file paths and RAM size (parameter M from task description)
   */
  virtual size_t seekOn(size_t pivot) = 0;

  /**
   * flush current buffer data on disk
   */
  virtual void load2Disk() = 0;

  /**
   * returns buffer
   */
  virtual Buffer& buffer() = 0;

  /**
   * returns current RAM size
   */
  virtual size_t getRamSize() const = 0;

  /**
   * returns current pivot
   */
  virtual size_t& pivot() = 0;

  virtual const std::string& defaultInputFile() const = 0;

  virtual const std::string& defaultOutputFile() const = 0;
};

} // namespace tape
