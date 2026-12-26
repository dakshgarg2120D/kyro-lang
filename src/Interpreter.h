#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "Ast.h"
#include "Environment.h"
#include "Error.h"

struct Function {
    StmtPtr declaration;
    std::shared_ptr<Environment> closure;  // scope where it was defined
};

struct Builtin {
    std::string name;
    size_t arity;
    std::function<Value(const std::vector<Value>&, const Token&)> call;
};

// Walks the AST and executes it.
class Interpreter {
public:
    Interpreter();
    void run(const std::vector<StmtPtr>& program);

private:
    std::shared_ptr<Environment> globals;
    std::shared_ptr<Environment> env;
    int callDepth = 0;

    void addBuiltin(const std::string& name, size_t arity,
                    std::function<Value(const std::vector<Value>&, const Token&)> fn);
    void execute(const StmtPtr& s);
    void executeBlock(const std::vector<StmtPtr>& body, std::shared_ptr<Environment> scope);
    Value evaluate(const ExprPtr& e);
    Value binary(const ExprPtr& e);
    Value call(const ExprPtr& e);
    Value& element(const Value& array, const Value& index, const Token& at);
};
