#include "compiler.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <llvm/Support/MemoryBuffer.h>

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s input.c output.lua\n", argv[0]);
    return 1;
  }

  auto source = llvm::MemoryBuffer::getFile(argv[1]);
  if (!source) {
    fprintf(stderr, "%s: %s\n", argv[1], source.getError().message().c_str());
    return 1;
  }

  auto lua = compile((*source)->getBuffer(), argv[1]);
  if (!lua) {
    return 1;
  }

  std::error_code error;
  if (std::filesystem::equivalent(argv[1], argv[2], error)) {
    fprintf(stderr, "Expected a separate output file\n");
    return 1;
  }

  std::ofstream file(argv[2]);
  file << *lua;
  file.close();
  if (!file) {
    fprintf(stderr, "Failed to write %s\n", argv[2]);
    return 1;
  }
}
