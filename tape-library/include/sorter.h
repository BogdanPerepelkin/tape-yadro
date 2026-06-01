#pragma once

#include "tape.h"

#include <cstddef>
#include <vector>

namespace tape {

class Sorter {
public:
  /**
   * implementation of merge sort.
   *
   * efficient in this task - tape due to optimizing amount of seeking in source
   */
  void run(Tape& from, Tape& to);

private:
  struct MergePair {
    size_t leftStart;
    size_t leftLen;
    size_t rightStart;
    size_t rightLen;
  };

  size_t size = 0;

  void lowSort(Tape& tape);
  void processEpoch(Tape& src, Tape& dst, size_t runSize);
  void copy(Tape& src, Tape& dst, size_t srcStart, size_t count, size_t dstStart);
  void mergeImpl(Tape& src, Tape& dst, const MergePair& pair);
  void refillBlock(Tape& src, size_t& pos, size_t& remaining, std::vector<ll>& buf, size_t& index);
  void flushOutBuffer(Tape& dst, std::vector<ll>& outBuf, size_t dstPos);
};

} // namespace tape
