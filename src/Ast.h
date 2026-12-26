#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Token.h"
#include "Value.h"

struct Expr;
struct Stmt;
using ExprPtr = std::shared_ptr<Expr>;
using StmtPtr = std::shared_ptr<Stmt>;

enum class ExprKind {
    Literal, Variable, Assign, Unary, Binary, Logical,
    Call, Array, Index, IndexAssign
};

// Which children are used depends on the kind:
//   Assign: a = value          Unary: a = operand
//   Binary/Logical: a op b     Call: a = callee, list = arguments
//   Array: list = items        Index: a[b]        IndexAssign: a[b] = c
struct Expr {
    ExprKind kind;
    Token token;          // operator or name, also used for error location
    Value literal;
    ExprPtr a, b, c;
    std::vector<ExprPtr> list;

    Expr(ExprKind k, Token t) : kind(k), token(std::move(t)) {}
};

enum class StmtKind {
    Expression, Print, Let, Block, If, Loop, Break, Continue, Function, Return
};

// Loop is used for both while and for (expr = condition, step = increment).
struct Stmt {
    StmtKind kind;
    Token token;
    ExprPtr expr;
    ExprPtr step;
    StmtPtr thenBranch;               // if branch or loop body
    StmtPtr elseBranch;
    std::vector<StmtPtr> body;        // block or function body
    std::vector<std::string> params;  // function parameters

    Stmt(StmtKind k, Token t) : kind(k), token(std::move(t)) {}
};
