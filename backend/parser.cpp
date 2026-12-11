#include "parser.h"
#include <stdexcept>
#include <string>

Parser::Parser(std::vector<Token> t) : toks(std::move(t)) {}

Token& Parser::cur() { return toks[pos]; }
Token& Parser::peekT(int off) {
    size_t i = pos + off;
    return i < toks.size() ? toks[i] : toks.back();
}
bool Parser::check(const std::string& t) { return cur().text == t; }
bool Parser::match(const std::string& t) { if (check(t)) { pos++; return true; } return false; }

Token Parser::expect(const std::string& t, const std::string& msg) {
    if (check(t)) return toks[pos++];
    throw std::runtime_error("Syntax Error: " + msg + " at line " +
                             std::to_string(cur().line) + ", column " +
                             std::to_string(cur().col) +
                             " (got '" + cur().text + "')");
}

static Token expectIdent(std::vector<Token>& toks, size_t& pos, const std::string& msg) {
    Token& t = toks[pos];
    if (t.type != TokType::IDENT)
        throw std::runtime_error("Syntax Error: " + msg + " at line " +
                                 std::to_string(t.line) + ", column " +
                                 std::to_string(t.col) +
                                 " (got '" + t.text + "')");
    pos++;
    return t;
}

std::vector<StmtPtr> Parser::parseProgram() {
    std::vector<StmtPtr> prog;
    while (cur().type != TokType::END) prog.push_back(parseStatement());
    return prog;
}

StmtPtr Parser::parseStatement() {
    if (check("dhoro")) return parseDecl();
    if (check("likho")) return parsePrint();
    if (check("jodi")) return parseIf();
    if (check("jotokkhon")) return parseWhile();
    if (check("kaj")) return parseFunc();
    if (check("ferot")) return parseReturn();
    if (check("{")) return parseBlock();
    return parseAssignOrExpr();
}

StmtPtr Parser::parseDecl() {
    int l = cur().line;
    expect("dhoro", "expected 'dhoro'");
    Token id = expectIdent(toks, pos, "expected variable name after 'dhoro'");
    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::Decl;
    st->name = id.text;
    st->line = l;
    if (match("=")) st->expr = parseExpr();
    expect(";", "missing ';' after declaration");
    return st;
}

StmtPtr Parser::parsePrint() {
    int l = cur().line;
    expect("likho", "expected 'likho'");
    expect("(", "expected '(' after 'likho'");
    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::Print;
    st->line = l;
    st->expr = parseExpr();
    expect(")", "expected ')' after print argument");
    expect(";", "missing ';' after 'likho' statement");
    return st;
}

StmtPtr Parser::parseIf() {
    int l = cur().line;
    expect("jodi", "expected 'jodi'");
    expect("(", "expected '(' after 'jodi'");
    auto cond = parseExpr();
    expect(")", "expected ')' after 'jodi' condition");

    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::If;
    st->line = l;
    st->expr = cond;

    if (check("{")) st->thenB = parseBlock();
    else st->thenB = parseStatement();

    if (match("nahole")) {
        if (check("{")) st->elseB = parseBlock();
        else st->elseB = parseStatement();
    }
    return st;
}

StmtPtr Parser::parseWhile() {
    int l = cur().line;
    expect("jotokkhon", "expected 'jotokkhon'");
    expect("(", "expected '(' after 'jotokkhon'");
    auto cond = parseExpr();
    expect(")", "expected ')' after 'jotokkhon' condition");

    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::While;
    st->line = l;
    st->expr = cond;

    if (check("{")) {
        auto blk = parseBlock();
        st->body = blk->body;
    } else {
        st->body.push_back(parseStatement());
    }
    return st;
}

StmtPtr Parser::parseFunc() {
    int l = cur().line;
    expect("kaj", "expected 'kaj'");
    Token name = expectIdent(toks, pos, "expected function name after 'kaj'");
    expect("(", "expected '(' after function name");

    std::vector<std::string> params;
    if (!check(")")) {
        params.push_back(expectIdent(toks, pos, "expected parameter name").text);
        while (match(","))
            params.push_back(expectIdent(toks, pos, "expected parameter name").text);
    }
    expect(")", "expected ')' after parameter list");

    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::FuncDecl;
    st->name = name.text;
    st->params = params;
    st->line = l;

    auto body = parseBlock();
    st->body = body->body;
    return st;
}

StmtPtr Parser::parseReturn() {
    int l = cur().line;
    expect("ferot", "expected 'ferot'");
    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::Return;
    st->line = l;
    if (!check(";")) st->expr = parseExpr();
    expect(";", "missing ';' after 'ferot'");
    return st;
}

StmtPtr Parser::parseBlock() {
    int l = cur().line;
    expect("{", "expected '{'");
    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::Block;
    st->line = l;
    while (!check("}") && cur().type != TokType::END)
        st->body.push_back(parseStatement());
    expect("}", "missing '}'");
    return st;
}

StmtPtr Parser::parseAssignOrExpr() {
    int l = cur().line;
    auto e = parseExpr();
    if (match("=")) {
        if (e->kind != ExprKind::Ident)
            throw std::runtime_error("Syntax Error: left side of '=' must be a variable name at line " +
                                     std::to_string(l));
        auto rhs = parseExpr();
        expect(";", "missing ';' after assignment");
        auto st = std::make_shared<Stmt>();
        st->kind = StmtKind::Assign;
        st->name = e->text;
        st->expr = rhs;
        st->line = l;
        return st;
    }
    expect(";", "missing ';' after expression");
    auto st = std::make_shared<Stmt>();
    st->kind = StmtKind::ExprStmt;
    st->expr = e;
    st->line = l;
    return st;
}

ExprPtr Parser::parseExpr() { return parseLogicOr(); }

ExprPtr Parser::parseLogicOr() {
    auto left = parseLogicAnd();
    while (check("||")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseLogicAnd();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseLogicAnd() {
    auto left = parseEquality();
    while (check("&&")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseEquality();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseEquality() {
    auto left = parseComparison();
    while (check("==") || check("!=")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseComparison();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseComparison() {
    auto left = parseTerm();
    while (check("<") || check(">") || check("<=") || check(">=")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseTerm();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseTerm() {
    auto left = parseFactor();
    while (check("+") || check("-")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseFactor();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseFactor() {
    auto left = parseUnary();
    while (check("*") || check("/") || check("%")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto right = parseUnary();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::BinOp; e->text = op;
        e->left = left; e->right = right; e->line = l;
        left = e;
    }
    return left;
}

ExprPtr Parser::parseUnary() {
    if (check("!") || check("-")) {
        int l = cur().line; std::string op = cur().text; pos++;
        auto operand = parseUnary();
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::Unary; e->text = op;
        e->operand = operand; e->line = l;
        return e;
    }
    return parsePrimary();
}

ExprPtr Parser::parsePrimary() {
    Token t = cur();

    if (t.type == TokType::NUMBER) {
        pos++;
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::Num;
        e->numVal = std::stod(t.text);
        e->line = t.line;
        return e;
    }

    if (t.type == TokType::STRING) {
        pos++;
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::Str;
        e->text = t.text;
        e->line = t.line;
        return e;
    }

    if (t.type == TokType::IDENT || t.text == "poro") {
        pos++;
        if (check("(")) {
            pos++;
            auto e = std::make_shared<Expr>();
            e->kind = ExprKind::Call;
            e->text = t.text;
            e->line = t.line;
            if (!check(")")) {
                e->args.push_back(parseExpr());
                while (match(",")) e->args.push_back(parseExpr());
            }
            expect(")", "expected ')' after function arguments");
            return e;
        }
        auto e = std::make_shared<Expr>();
        e->kind = ExprKind::Ident;
        e->text = t.text;
        e->line = t.line;
        return e;
    }

    if (t.text == "(") {
        pos++;
        auto e = parseExpr();
        expect(")", "expected ')'");
        return e;
    }

    throw std::runtime_error("Syntax Error: unexpected token '" + t.text +
                             "' at line " + std::to_string(t.line) +
                             ", column " + std::to_string(t.col));
}
