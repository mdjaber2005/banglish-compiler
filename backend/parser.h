#pragma once
#include "ast.h"
#include <vector>
#include <string>

class Parser {
public:
    explicit Parser(std::vector<Token> toks);
    std::vector<StmtPtr> parseProgram();

private:
    std::vector<Token> toks;
    size_t pos = 0;

    Token& cur();
    Token& peekT(int off = 1);
    bool check(const std::string& t);
    bool match(const std::string& t);
    Token expect(const std::string& t, const std::string& msg);

    StmtPtr parseStatement();
    StmtPtr parseDecl();
    StmtPtr parsePrint();
    StmtPtr parseIf();
    StmtPtr parseWhile();
    StmtPtr parseFunc();
    StmtPtr parseReturn();
    StmtPtr parseBlock();
    StmtPtr parseAssignOrExpr();

    ExprPtr parseExpr();
    ExprPtr parseLogicOr();
    ExprPtr parseLogicAnd();
    ExprPtr parseEquality();
    ExprPtr parseComparison();
    ExprPtr parseTerm();
    ExprPtr parseFactor();
    ExprPtr parseUnary();
    ExprPtr parsePrimary();
};
