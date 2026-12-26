#pragma once
#include <stdexcept>
#include <string>

// One error type for lexing, parsing and runtime errors.
struct KyroError : std::runtime_error {
    KyroError(const std::string& kind, const std::string& msg, int line, int col)
        : std::runtime_error("[line " + std::to_string(line) + ", col " +
                             std::to_string(col) + "] " + kind + " error: " + msg) {}
};
