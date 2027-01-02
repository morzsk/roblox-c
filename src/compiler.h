#pragma once

#include <llvm/ADT/StringRef.h>
#include <optional>
#include <string>

std::optional<std::string> compile(llvm::StringRef source,
                                   llvm::StringRef filename = "input.c");
