#include "semantic.h"
#include <stdexcept>
#include <string>

void SemanticAnalyzer::analyze(const std::vector<StmtPtr>& prog) {
    for (auto& s : prog) visitStmt(s);
}

void SemanticAnalyzer::visitStmt(const StmtPtr& s) {
    if (!s) return;
    switch (s->kind) {
        case StmtKind::Decl:
            if (declared.count(s->name))
                throw std::runtime_error("Semantic Error: variable '" + s->name +
                                         "' redeclared at line " + std::to_string(s->line));
            if (s->expr) visitExpr(s->expr);
            declared.insert(s->name);
            break;
        case StmtKind::Assign:
            if (!declared.count(s->name))
                throw std::runtime_error("Semantic Error: undeclared variable '" + s->name +
                                         "' at line " + std::to_string(s->line));
            if (s->expr) visitExpr(s->expr);
            break;
        case StmtKind::Print:
            if (s->expr) visitExpr(s->expr);
            break;
        case StmtKind::If:
            visitExpr(s->expr);
            visitStmt(s->thenB);
            visitStmt(s->elseB);
            break;
        case StmtKind::While:
            visitExpr(s->expr);
            for (auto& b : s->body) visitStmt(b);
            break;
        case StmtKind::FuncDecl:
            funcArity[s->name] = (int)s->params.size();
            for (auto& p : s->params) declared.insert(p);
            for (auto& b : s->body) visitStmt(b);
            break;
        case StmtKind::Return:
            if (s->expr) visitExpr(s->expr);
            break;
        case StmtKind::Block:
            for (auto& b : s->body) visitStmt(b);
            break;
        case StmtKind::ExprStmt:
            if (s->expr) visitExpr(s->expr);
            break;
    }
}

void SemanticAnalyzer::visitExpr(const ExprPtr& e) {
    if (!e) return;

    if (e->kind == ExprKind::Ident && !declared.count(e->text))
        throw std::runtime_error("Semantic Error: undeclared variable '" + e->text +
                                 "' at line " + std::to_string(e->line));

    if (e->kind == ExprKind::Call) {
        auto it = funcArity.find(e->text);
        if (it != funcArity.end() && (int)e->args.size() != it->second)
            throw std::runtime_error("Semantic Error: function '" + e->text +
                                     "' expects " + std::to_string(it->second) +
                                     " args, got " + std::to_string(e->args.size()) +
                                     " at line " + std::to_string(e->line));
        for (auto& a : e->args) visitExpr(a);
    }

    visitExpr(e->left);
    visitExpr(e->right);
    visitExpr(e->operand);
}
