#include "sorter.h"
#include "tape-impl.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>

namespace {

using TapeType = tape::TapeImpl;
using TapeValue = tape::ll;

std::vector<TapeValue> readAllValues(const std::filesystem::path& path) {
  std::vector<TapeValue> values;
  std::ifstream in(path, std::ios::binary);
  if (!in.is_open()) {
    return values;
  }

  TapeValue value;
  while (in.read(reinterpret_cast<char*>(&value), sizeof(value))) {
    values.push_back(value);
  }
  return values;
}

void writeValuesToFile(const std::filesystem::path& path, const std::vector<TapeValue>& values) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  ASSERT_TRUE(out.is_open());
  out.write(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(TapeValue));
}

void writeConfigFile(const std::filesystem::path& path, size_t ramSize) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  ASSERT_TRUE(out.is_open());
  out << "{\n";
  out << "  \"ram_size\": " << ramSize << ",\n";
  out << "  \"input_file\": \"\",\n";
  out << "  \"output_file\": \"\"\n";
  out << "}\n";
}

void runSorterOnValues(const std::vector<TapeValue>& values, std::vector<TapeValue>& outputValues) {
  namespace fs = std::filesystem;
  fs::path inputPath = fs::temp_directory_path() / "tape_sort_input.bin";
  fs::path outputPath = fs::temp_directory_path() / "tape_sort_output.bin";
  fs::path configPath = fs::path(__FILE__).parent_path().parent_path() / "tape-library" / "config.json";

  writeValuesToFile(inputPath, values);
  writeValuesToFile(outputPath, std::vector<TapeValue>{});

  TapeType from(inputPath.string(), configPath.string());
  TapeType to(outputPath.string(), configPath.string());
  tape::Sorter sorter;
  sorter.run(from, to);

  outputValues = readAllValues(outputPath);
  fs::remove(inputPath);
  fs::remove(outputPath);
}

void runSorterOnValues(
    const std::vector<TapeValue>& values,
    std::vector<TapeValue>& outputValues,
    const std::filesystem::path& configPath
) {
  namespace fs = std::filesystem;
  fs::path inputPath = fs::temp_directory_path() / "tape_sort_input.bin";
  fs::path outputPath = fs::temp_directory_path() / "tape_sort_output.bin";

  writeValuesToFile(inputPath, values);
  writeValuesToFile(outputPath, std::vector<TapeValue>{});

  TapeType from(inputPath.string(), configPath.string());
  TapeType to(outputPath.string(), configPath.string());
  tape::Sorter sorter;
  sorter.run(from, to);

  outputValues = readAllValues(outputPath);
  fs::remove(inputPath);
  fs::remove(outputPath);
}

} // namespace

TEST(SimpleTapeTest, ReadsConfigAndInitializesTape) {
  namespace fs = std::filesystem;
  fs::path tempPath = fs::temp_directory_path() / "tape_test_input.bin";

  std::vector<TapeValue> values = {10, 5, 20, 15, 0};
  writeValuesToFile(tempPath, values);

  fs::path configPath = fs::path(__FILE__).parent_path().parent_path() / "tape-library" / "config.json";
  TapeType tape(tempPath.string(), configPath.string());
  EXPECT_EQ(tape.getRamSize(), 5u);
  EXPECT_EQ(tape.defaultInputFile(), "/Users/bogdan/ct-dance/stagca/yadro/tape-yadro/test-data/input.txt");
  EXPECT_EQ(tape.defaultOutputFile(), "/Users/bogdan/ct-dance/stagca/yadro/tape-yadro/test-data/output.txt");
  EXPECT_EQ(tape.buffer().size(), 0u);

  size_t readCount = tape.seekOn(0);
  EXPECT_EQ(readCount, 5u);
  EXPECT_EQ(tape.buffer().size(), 5u);
  EXPECT_EQ(values, tape.buffer());

  fs::remove(tempPath);
}

TEST(SimpleTapeTest, SortsDataWithSorter) {
  std::vector<TapeValue> values = {8, 3, 1, 4, 7, 2, 6, 5};
  std::vector<TapeValue> actual;
  runSorterOnValues(values, actual);

  std::sort(values.begin(), values.end());
  EXPECT_EQ(values, actual);
}

TEST(SimpleTapeTest, SortsLargeVolumeData) {
  std::vector<TapeValue> values(20000);
  for (size_t i = 0; i < values.size(); ++i) {
    values[i] = static_cast<TapeValue>(values.size() - i);
  }

  std::vector<TapeValue> actual;
  runSorterOnValues(values, actual);

  std::sort(values.begin(), values.end());
  EXPECT_EQ(values, actual);
}

TEST(SimpleTapeTest, SortsRandomData) {
  std::mt19937 rng(12345);
  std::uniform_int_distribution<int> dist(0, 100000);

  std::vector<TapeValue> values(5000);
  for (auto& value : values) {
    value = static_cast<TapeValue>(dist(rng));
  }

  std::vector<TapeValue> actual;
  runSorterOnValues(values, actual);

  std::sort(values.begin(), values.end());
  EXPECT_EQ(values, actual);
}

TEST(SimpleTapeTest, SortsVaryingSizesWithRamSizes) {
  namespace fs = std::filesystem;
  fs::path configPath = fs::temp_directory_path() / "tape_sort_ram_config.json";

  std::vector<size_t> sizes = {1, 2, 3, 5, 10, 20, 50};
  std::vector<size_t> ramSizes = {1, 2, 3, 5, 8, 16};

  for (size_t size : sizes) {
    std::vector<TapeValue> values(size);
    for (size_t i = 0; i < size; ++i) {
      values[i] = static_cast<TapeValue>((size - i) * 11 + static_cast<int>(size));
    }

    for (size_t ramSize : ramSizes) {
      writeConfigFile(configPath, ramSize);

      std::vector<TapeValue> actual;
      runSorterOnValues(values, actual, configPath);

      std::sort(values.begin(), values.end());
      EXPECT_EQ(values, actual) << "size=" << size << " ramSize=" << ramSize;
    }
  }

  fs::remove(configPath);
}
