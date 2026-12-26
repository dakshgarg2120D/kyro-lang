#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "Value.h"

// One scope. Lookups walk outwards through parent scopes.
class Environment {
public:
    explicit Environment(std::shared_ptr<Environment> parentScope = nullptr)
        : parent(std::move(parentScope)) {}

    bool isGlobal() const { return !parent; }
    bool hasLocal(const std::string& name) const { return values.count(name) > 0; }
    void define(const std::string& name, Value v) { values[name] = std::move(v); }

    // Returns nullptr if the variable does not exist.
    Value* find(const std::string& name) {
        auto it = values.find(name);
        if (it != values.end()) return &it->second;
        return parent ? parent->find(name) : nullptr;
    }

private:
    std::unordered_map<std::string, Value> values;
    std::shared_ptr<Environment> parent;
};
