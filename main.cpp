#include "sorter.h"
#include "tape-impl.h"

#include <iostream>
#include <string>

static void printHelp() {
  std::printf("use like this: input-file-name output-file-name");
}

int main(int argc, char* argv[]) {
  if (argc == 1) {
    printHelp();
    return 1;
  }

  if (argc > 1) {
    std::string arg = argv[1];
    if (arg == "--help") {
      printHelp();
      return 0;
    }
  }

  if (argc != 3) {
    std::cerr << "expected <= 2 args" << std::endl;
    printHelp();
    return 1;
  }

  std::string inputFile = argv[1];
  std::string outputFile = argv[2];

  try {
    tape::TapeImpl from(inputFile, "tape-library/config.json");
    tape::TapeImpl to(outputFile, "tape-library/config.json");
    tape::Sorter sorter;
    sorter.run(from, to);
  } catch (const std::exception& ex) {
    std::cerr << "[main err]: " << ex.what() << std::endl;
    return 1;
  }

  return 0;
}
