#pragma once
#include <string>
#include <vector>
#include <memory>

struct Expr;
struct Stmt;
using ExprPtr = std::shared_ptr<Expr>;
using StmtPtr = std::shared_ptr<Stmt>;

enum class TokType { NUMBER, STRING, IDENT, KEYWORD, OP, PUNCT, END };

struct Token {
    TokType type;
    std::string text;
    int line;
    int col;
};

enum class ExprKind { Num, Str, Ident, BinOp, Unary, Call };

struct Expr {
    ExprKind kind;
    std::string text;
    double numVal = 0;
    ExprPtr left;
    ExprPtr right;
    ExprPtr operand;
    std::vector<ExprPtr> args;
    int line = 0;
};

enum class StmtKind { Decl, Assign, Print, If, While, FuncDecl, Return, Block, ExprStmt };

struct Stmt {
    StmtKind kind;
    std::string name;
    ExprPtr expr;
    StmtPtr thenB;
    StmtPtr elseB;
    std::vector<StmtPtr> body;
    std::vector<std::string> params;
    int line = 0;
};
