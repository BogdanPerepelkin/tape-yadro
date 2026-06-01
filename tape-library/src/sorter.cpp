#include "sorter.h"

#include <algorithm>
#include <vector>

namespace tape {

void Sorter::run(Tape& from, Tape& to) {
  lowSort(from);
  if (size == 0) {
    return;
  }

  if (size <= from.getRamSize()) {
    if (&from != &to) {
      copy(from, to, 0, size, 0);
    }
    return;
  }

  Tape* src = &from;
  Tape* dst = &to;
  bool lastOutputInTo = false;
  size_t runSize = from.getRamSize();

  while (runSize < size) {
    processEpoch(*src, *dst, runSize);
    lastOutputInTo = (dst == &to);
    runSize *= 2;
    std::swap(src, dst);
  }

  if (!lastOutputInTo) {
    copy(*src, to, 0, size, 0);
  }
}

void Sorter::lowSort(Tape& tape) {
  tape.pivot() = 0;
  while (true) {
    size_t curNumRead = tape.seekOn(tape.pivot());
    size += curNumRead;

    std::sort(tape.buffer().begin(), tape.buffer().end());
    tape.load2Disk();
    tape.pivot() += tape.getRamSize();

    if (curNumRead != tape.getRamSize()) {
      break;
    }
  }
}

void Sorter::processEpoch(Tape& src, Tape& dst, size_t runSize) {
  for (size_t pairStart = 0; pairStart < size; pairStart += 2 * runSize) {
    MergePair pair{
        pairStart,
        std::min(runSize, size - pairStart),
        0,
        0,
    };
    pair.rightStart = pair.leftStart + pair.leftLen;
    if (pair.rightStart < size) {
      pair.rightLen = std::min(runSize, size - pair.rightStart);
    }

    if (!(pair.rightLen > 0)) {
      copy(src, dst, pair.leftStart, pair.leftLen, pair.leftStart);
    } else {
      mergeImpl(src, dst, pair);
    }
  }
}

void Sorter::copy(Tape& src, Tape& dst, size_t srcStart, size_t count, size_t dstStart) {
  size_t readPos = srcStart;
  size_t writePos = dstStart;
  size_t remaining = count;

  while (remaining > 0) {
    size_t chunk = std::min(remaining, src.getRamSize());
    size_t readCount = src.seekOn(readPos);
    if (readCount == 0) {
      break;
    }
    dst.pivot() = writePos;
    dst.buffer().assign(src.buffer().begin(), src.buffer().begin() + std::min(chunk, readCount));
    dst.load2Disk();

    readPos += chunk;
    writePos += chunk;
    remaining -= chunk;
  }
}

void Sorter::mergeImpl(Tape& src, Tape& dst, const MergePair& pair) {
  size_t leftPos = pair.leftStart;
  size_t rightPos = pair.rightStart;
  size_t leftRemaining = pair.leftLen;
  size_t rightRemaining = pair.rightLen;
  size_t leftIndex = 0;
  size_t rightIndex = 0;

  std::vector<ll> leftBuf;
  std::vector<ll> rightBuf;
  std::vector<ll> outBuf;
  outBuf.reserve(dst.getRamSize());

  refillBlock(src, leftPos, leftRemaining, leftBuf, leftIndex);
  refillBlock(src, rightPos, rightRemaining, rightBuf, rightIndex);
  size_t writePos = pair.leftStart;

  while ((leftIndex < leftBuf.size()) || (leftRemaining > 0) || (rightIndex < rightBuf.size()) ||
         (rightRemaining > 0)) {
    if (leftIndex >= leftBuf.size() && leftRemaining > 0) {
      refillBlock(src, leftPos, leftRemaining, leftBuf, leftIndex);
    }
    if (rightIndex >= rightBuf.size() && rightRemaining > 0) {
      refillBlock(src, rightPos, rightRemaining, rightBuf, rightIndex);
    }

    bool chooseLeft = false;
    if (leftIndex < leftBuf.size() && rightIndex < rightBuf.size()) {
      chooseLeft = leftBuf[leftIndex] <= rightBuf[rightIndex];
    } else if (leftIndex < leftBuf.size()) {
      chooseLeft = true;
    } else if (rightIndex < rightBuf.size()) {
      chooseLeft = false;
    } else {
      break;
    }

    if (chooseLeft) {
      outBuf.push_back(leftBuf[leftIndex++]);
    } else {
      outBuf.push_back(rightBuf[rightIndex++]);
    }

    if (outBuf.size() >= dst.getRamSize()) {
      flushOutBuffer(dst, outBuf, writePos);
      writePos += dst.getRamSize();
    }
  }

  while (leftIndex < leftBuf.size()) {
    outBuf.push_back(leftBuf[leftIndex++]);
    if (outBuf.size() >= dst.getRamSize()) {
      flushOutBuffer(dst, outBuf, writePos);
      writePos += dst.getRamSize();
    }
  }
  while (leftRemaining > 0) {
    refillBlock(src, leftPos, leftRemaining, leftBuf, leftIndex);
    for (; leftIndex < leftBuf.size(); ++leftIndex) {
      outBuf.push_back(leftBuf[leftIndex]);
      if (outBuf.size() >= dst.getRamSize()) {
        flushOutBuffer(dst, outBuf, writePos);
        writePos += dst.getRamSize();
      }
    }
  }

  while (rightIndex < rightBuf.size()) {
    outBuf.push_back(rightBuf[rightIndex++]);
    if (outBuf.size() >= dst.getRamSize()) {
      flushOutBuffer(dst, outBuf, writePos);
      writePos += dst.getRamSize();
    }
  }
  while (rightRemaining > 0) {
    refillBlock(src, rightPos, rightRemaining, rightBuf, rightIndex);
    for (; rightIndex < rightBuf.size(); ++rightIndex) {
      outBuf.push_back(rightBuf[rightIndex]);
      if (outBuf.size() >= dst.getRamSize()) {
        flushOutBuffer(dst, outBuf, writePos);
        writePos += dst.getRamSize();
      }
    }
  }

  if (!outBuf.empty()) {
    flushOutBuffer(dst, outBuf, writePos);
  }
}

void Sorter::refillBlock(Tape& src, size_t& pos, size_t& remaining, std::vector<ll>& buf, size_t& index) {
  if (remaining == 0) {
    buf.clear();
    index = 0;
    return;
  }
  size_t readCount = src.seekOn(pos);
  size_t useCount = std::min(readCount, std::min(remaining, src.getRamSize()));
  buf.assign(src.buffer().begin(), src.buffer().begin() + useCount);
  pos += useCount;
  remaining -= useCount;
  index = 0;
}

void Sorter::flushOutBuffer(Tape& dst, std::vector<ll>& outBuf, size_t dstPos) {
  if (!outBuf.empty()) {
    dst.pivot() = dstPos;
    dst.buffer() = outBuf;
    dst.load2Disk();
    outBuf.clear();
  }
}

} // namespace tape
