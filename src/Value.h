#pragma once
#include <memory>
#include <string>
#include <variant>
#include <vector>

struct Array;
struct Function;
struct Builtin;

// Any value a Kyro variable can hold. monostate means null.
using Value = std::variant<std::monostate, double, bool, std::string,
                           std::shared_ptr<Array>, std::shared_ptr<Function>,
                           std::shared_ptr<Builtin>>;

struct Array {
    std::vector<Value> items;
};

bool isTruthy(const Value& v);
std::string toString(const Value& v, int depth = 0);
std::string typeName(const Value& v);
