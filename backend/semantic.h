#pragma once
#include "ast.h"
#include <unordered_map>
#include <unordered_set>

class SemanticAnalyzer {
public:
    void analyze(const std::vector<StmtPtr>& prog);
private:
    std::unordered_set<std::string> declared;
    std::unordered_map<std::string, int> funcArity;
    void visitStmt(const StmtPtr& s);
    void visitExpr(const ExprPtr& e);
};
