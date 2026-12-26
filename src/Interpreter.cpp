#include "Interpreter.h"
#include <chrono>
#include <cmath>
#include <iostream>

namespace {
// Used to jump out of loops and functions.
struct BreakSignal {};
struct ContinueSignal {};
struct ReturnSignal { Value value; };

KyroError runtimeError(const Token& t, const std::string& message) {
    return KyroError("Runtime", message, t.line, t.col);
}

double number(const Value& v, const Token& t) {
    if (const double* d = std::get_if<double>(&v)) return *d;
    throw runtimeError(t, "expected a number, got " + typeName(v));
}

// Restores the previous scope even when an exception passes through.
struct ScopeGuard {
    std::shared_ptr<Environment>& current;
    std::shared_ptr<Environment> previous;
    ScopeGuard(std::shared_ptr<Environment>& cur, std::shared_ptr<Environment> next)
        : current(cur), previous(cur) { current = std::move(next); }
    ~ScopeGuard() { current = previous; }
};

struct DepthGuard {
    int& depth;
    explicit DepthGuard(int& d) : depth(d) { depth++; }
    ~DepthGuard() { depth--; }
};
}  // namespace

void Interpreter::addBuiltin(
    const std::string& name, size_t arity,
    std::function<Value(const std::vector<Value>&, const Token&)> fn) {
    auto b = std::make_shared<Builtin>();
    b->name = name;
    b->arity = arity;
    b->call = std::move(fn);
    globals->define(name, b);
}

Interpreter::Interpreter()
    : globals(std::make_shared<Environment>()), env(globals) {
    addBuiltin("input", 0, [](const std::vector<Value>&, const Token&) -> Value {
        std::string line;
        if (!std::getline(std::cin, line)) return std::monostate{};
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    });
    addBuiltin("num", 1, [](const std::vector<Value>& args, const Token& t) -> Value {
        std::string text = toString(args[0]);
        try {
            size_t used = 0;
            double d = std::stod(text, &used);
            if (used == text.size()) return d;
        } catch (const std::logic_error&) {
        }
        throw runtimeError(t, "cannot convert '" + text + "' to a number");
    });
    addBuiltin("str", 1, [](const std::vector<Value>& args, const Token&) -> Value {
        return toString(args[0]);
    });
    addBuiltin("len", 1, [](const std::vector<Value>& args, const Token& t) -> Value {
        if (auto* s = std::get_if<std::string>(&args[0]))
            return static_cast<double>(s->size());
        if (auto* a = std::get_if<std::shared_ptr<Array>>(&args[0]))
            return static_cast<double>((*a)->items.size());
        throw runtimeError(t, "len needs a string or an array");
    });
    addBuiltin("push", 2, [](const std::vector<Value>& args, const Token& t) -> Value {
        if (auto* a = std::get_if<std::shared_ptr<Array>>(&args[0])) {
            (*a)->items.push_back(args[1]);
            return std::monostate{};
        }
        throw runtimeError(t, "push needs an array");
    });
    addBuiltin("pop", 1, [](const std::vector<Value>& args, const Token& t) -> Value {
        auto* a = std::get_if<std::shared_ptr<Array>>(&args[0]);
        if (!a || (*a)->items.empty()) throw runtimeError(t, "pop needs a non-empty array");
        Value last = (*a)->items.back();
        (*a)->items.pop_back();
        return last;
    });
    addBuiltin("floor", 1, [](const std::vector<Value>& args, const Token& t) -> Value {
        return std::floor(number(args[0], t));
    });
    addBuiltin("clock", 0, [](const std::vector<Value>&, const Token&) -> Value {
        using namespace std::chrono;
        return duration<double>(steady_clock::now().time_since_epoch()).count();
    });
}

void Interpreter::run(const std::vector<StmtPtr>& program) {
    for (const StmtPtr& s : program) execute(s);
}

void Interpreter::executeBlock(const std::vector<StmtPtr>& body,
                               std::shared_ptr<Environment> scope) {
    ScopeGuard guard(env, std::move(scope));
    for (const StmtPtr& s : body) execute(s);
}

void Interpreter::execute(const StmtPtr& s) {
    switch (s->kind) {
        case StmtKind::Expression:
            evaluate(s->expr);
            break;
        case StmtKind::Print:
            std::cout << toString(evaluate(s->expr)) << std::endl;
            break;
        case StmtKind::Let: {
            Value v = s->expr ? evaluate(s->expr) : Value{};
            if (!env->isGlobal() && env->hasLocal(s->token.text))
                throw runtimeError(s->token, "'" + s->token.text + "' already declared in this scope");
            env->define(s->token.text, v);
            break;
        }
        case StmtKind::Block:
            executeBlock(s->body, std::make_shared<Environment>(env));
            break;
        case StmtKind::If:
            if (isTruthy(evaluate(s->expr))) execute(s->thenBranch);
            else if (s->elseBranch) execute(s->elseBranch);
            break;
        case StmtKind::Loop:
            while (!s->expr || isTruthy(evaluate(s->expr))) {
                try {
                    execute(s->thenBranch);
                } catch (const BreakSignal&) {
                    break;
                } catch (const ContinueSignal&) {
                    // fall through to the step
                }
                if (s->step) evaluate(s->step);
            }
            break;
        case StmtKind::Break:
            throw BreakSignal{};
        case StmtKind::Continue:
            throw ContinueSignal{};
        case StmtKind::Function: {
            auto f = std::make_shared<Function>();
            f->declaration = s;
            f->closure = env;
            env->define(s->token.text, f);
            break;
        }
        case StmtKind::Return:
            throw ReturnSignal{s->expr ? evaluate(s->expr) : Value{}};
    }
}

Value& Interpreter::element(const Value& array, const Value& index, const Token& at) {
    auto* a = std::get_if<std::shared_ptr<Array>>(&array);
    if (!a) throw runtimeError(at, "only arrays can be indexed");
    double i = number(index, at);
    if (i != std::floor(i) || i < 0 || i >= static_cast<double>((*a)->items.size()))
        throw runtimeError(at, "array index out of range: " + toString(index));
    return (*a)->items[static_cast<size_t>(i)];
}

Value Interpreter::evaluate(const ExprPtr& e) {
    switch (e->kind) {
        case ExprKind::Literal:
            return e->literal;
        case ExprKind::Variable: {
            Value* v = env->find(e->token.text);
            if (!v) throw runtimeError(e->token, "undefined variable '" + e->token.text + "'");
            return *v;
        }
        case ExprKind::Assign: {
            Value value = evaluate(e->a);
            Value* v = env->find(e->token.text);
            if (!v) throw runtimeError(e->token, "undefined variable '" + e->token.text + "'");
            *v = value;
            return value;
        }
        case ExprKind::Unary: {
            Value right = evaluate(e->a);
            if (e->token.type == TokenType::BANG) return !isTruthy(right);
            return -number(right, e->token);
        }
        case ExprKind::Logical: {
            Value left = evaluate(e->a);
            // short circuit
            if (e->token.type == TokenType::OR) {
                if (isTruthy(left)) return left;
            } else if (!isTruthy(left)) {
                return left;
            }
            return evaluate(e->b);
        }
        case ExprKind::Binary:
            return binary(e);
        case ExprKind::Call:
            return call(e);
        case ExprKind::Array: {
            auto array = std::make_shared<Array>();
            for (const ExprPtr& item : e->list) array->items.push_back(evaluate(item));
            return array;
        }
        case ExprKind::Index: {
            Value array = evaluate(e->a);
            Value index = evaluate(e->b);
            return element(array, index, e->token);
        }
        case ExprKind::IndexAssign: {
            Value array = evaluate(e->a);
            Value index = evaluate(e->b);
            Value value = evaluate(e->c);
            element(array, index, e->token) = value;
            return value;
        }
    }
    return std::monostate{};
}

Value Interpreter::binary(const ExprPtr& e) {
    Value left = evaluate(e->a);
    Value right = evaluate(e->b);
    const Token& op = e->token;

    if (op.type == TokenType::EQUAL_EQUAL) return left == right;
    if (op.type == TokenType::BANG_EQUAL) return left != right;

    if (op.type == TokenType::PLUS) {
        // If either side is a string, join them.
        if (std::holds_alternative<std::string>(left) ||
            std::holds_alternative<std::string>(right))
            return toString(left) + toString(right);
    }

    double a = number(left, op);
    double b = number(right, op);
    switch (op.type) {
        case TokenType::PLUS: return a + b;
        case TokenType::MINUS: return a - b;
        case TokenType::STAR: return a * b;
        case TokenType::SLASH:
            if (b == 0) throw runtimeError(op, "division by zero");
            return a / b;
        case TokenType::PERCENT:
            if (b == 0) throw runtimeError(op, "division by zero");
            return std::fmod(a, b);
        case TokenType::LESS: return a < b;
        case TokenType::LESS_EQUAL: return a <= b;
        case TokenType::GREATER: return a > b;
        case TokenType::GREATER_EQUAL: return a >= b;
        default: throw runtimeError(op, "unknown operator");
    }
}

Value Interpreter::call(const ExprPtr& e) {
    Value callee = evaluate(e->a);
    std::vector<Value> args;
    for (const ExprPtr& arg : e->list) args.push_back(evaluate(arg));

    auto checkArity = [&](size_t expected) {
        if (args.size() != expected)
            throw runtimeError(e->token, "expected " + std::to_string(expected) +
                               " arguments, got " + std::to_string(args.size()));
    };

    if (auto* builtin = std::get_if<std::shared_ptr<Builtin>>(&callee)) {
        checkArity((*builtin)->arity);
        return (*builtin)->call(args, e->token);
    }

    auto* f = std::get_if<std::shared_ptr<Function>>(&callee);
    if (!f) throw runtimeError(e->token, "can only call functions");
    const StmtPtr& decl = (*f)->declaration;
    checkArity(decl->params.size());
    if (callDepth >= 1000) throw runtimeError(e->token, "stack overflow (recursion too deep)");

    auto scope = std::make_shared<Environment>((*f)->closure);
    for (size_t i = 0; i < args.size(); i++) scope->define(decl->params[i], args[i]);

    DepthGuard depth(callDepth);
    try {
        executeBlock(decl->body, scope);
    } catch (const ReturnSignal& r) {
        return r.value;
    }
    return std::monostate{};
}
