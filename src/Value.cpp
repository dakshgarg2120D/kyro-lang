#include "Value.h"
#include <sstream>
#include "Interpreter.h"

bool isTruthy(const Value& v) {
    if (std::holds_alternative<std::monostate>(v)) return false;
    if (const bool* b = std::get_if<bool>(&v)) return *b;
    return true;
}

std::string toString(const Value& v, int depth) {
    if (std::holds_alternative<std::monostate>(v)) return "null";
    if (const bool* b = std::get_if<bool>(&v)) return *b ? "true" : "false";
    if (const std::string* s = std::get_if<std::string>(&v)) return *s;
    if (const double* d = std::get_if<double>(&v)) {
        std::ostringstream out;
        out.precision(15);
        out << *d;
        return out.str();
    }
    if (const auto* a = std::get_if<std::shared_ptr<Array>>(&v)) {
        if (depth > 5) return "[...]";  // stops arrays that contain themselves
        std::string out = "[";
        for (size_t i = 0; i < (*a)->items.size(); i++) {
            if (i) out += ", ";
            out += toString((*a)->items[i], depth + 1);
        }
        return out + "]";
    }
    if (const auto* f = std::get_if<std::shared_ptr<Function>>(&v))
        return "<fn " + (*f)->declaration->token.text + ">";
    return "<builtin " + std::get<std::shared_ptr<Builtin>>(v)->name + ">";
}

std::string typeName(const Value& v) {
    static const char* names[] = {"null", "number", "bool", "string",
                                  "array", "function", "function"};
    return names[v.index()];
}
