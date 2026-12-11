#include "interpreter.h"
#include <stdexcept>
#include <sstream>
#include <cmath>
#include <cstdlib>

Interpreter::Interpreter(const std::string& in) : input(in) {
    scopes.push_back({});  // global scope
}

std::string Interpreter::readInputLine() {
    if (inputPos >= input.size()) return "";
    size_t nl = input.find('\n', inputPos);
    std::string line = (nl == std::string::npos)
        ? input.substr(inputPos)
        : input.substr(inputPos, nl - inputPos);
    inputPos = (nl == std::string::npos) ? input.size() : nl + 1;
    return line;
}

std::string* Interpreter::lookupVar(const std::string& name) {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto f = it->find(name);
        if (f != it->end()) return &f->second;
    }
    return nullptr;
}

void Interpreter::defineVar(const std::string& name, const std::string& val) {
    scopes.back()[name] = val;
}

static bool isNumeric(const std::string& s) {
    if (s.empty()) return false;
    char* end = nullptr;
    std::strtod(s.c_str(), &end);
    return end != s.c_str() && *end == '\0';
}

static double toNum(const std::string& s) {
    try { return std::stod(s); } catch (...) { return 0; }
}

static std::string numStr(double v) {
    std::ostringstream o;
    if (v == (long long)v) o << (long long)v;
    else o << v;
    return o.str();
}

std::string Interpreter::eval(const ExprPtr& e) {
    if (!e) return "0";

    switch (e->kind) {
        case ExprKind::Num:
            return numStr(e->numVal);

        case ExprKind::Str:
            return e->text;

        case ExprKind::Ident: {
            auto* v = lookupVar(e->text);
            if (!v)
                throw std::runtime_error("Runtime Error: undefined variable '" + e->text +
                                         "' at line " + std::to_string(e->line));
            return *v;
        }

        case ExprKind::Unary: {
            std::string v = eval(e->operand);
            if (e->text == "!")
                return (toNum(v) == 0 && v != "0" ? "0" : (toNum(v) != 0 ? "0" : "1"));
            return numStr(-toNum(v));
        }

        case ExprKind::Call: {
            if (e->text == "poro") return readInputLine();
            std::vector<std::string> args;
            for (auto& a : e->args) args.push_back(eval(a));
            return callFunction(e->text, args, e->line);
        }

        case ExprKind::BinOp: {
            std::string a = eval(e->left);
            std::string b = eval(e->right);
            std::string op = e->text;

            if (op == "+" && (!isNumeric(a) || !isNumeric(b)))
                return a + b;

            double x = toNum(a), y = toNum(b), r = 0;

            if (op == "+") r = x + y;
            else if (op == "-") r = x - y;
            else if (op == "*") r = x * y;
            else if (op == "/") {
                if (y == 0)
                    throw std::runtime_error("Runtime Error: division by zero at line " +
                                             std::to_string(e->line));
                r = x / y;
            }
            else if (op == "%") {
                if (y == 0)
                    throw std::runtime_error("Runtime Error: modulo by zero at line " +
                                             std::to_string(e->line));
                r = std::fmod(x, y);
            }
            else if (op == "==") r = (x == y);
            else if (op == "!=") r = (x != y);
            else if (op == "<")  r = (x < y);
            else if (op == ">")  r = (x > y);
            else if (op == "<=") r = (x <= y);
            else if (op == ">=") r = (x >= y);
            else if (op == "&&") r = (x != 0 && y != 0);
            else if (op == "||") r = (x != 0 || y != 0);

            return numStr(r);
        }
    }
    return "0";
}

std::string Interpreter::callFunction(const std::string& name,
                                      std::vector<std::string> args, int line) {
    auto it = funcs.find(name);
    if (it == funcs.end())
        throw std::runtime_error("Runtime Error: unknown function '" + name +
                                 "' at line " + std::to_string(line));
    StmtPtr fn = it->second;
    if (args.size() != fn->params.size())
        throw std::runtime_error("Runtime Error: function '" + name + "' expects " +
                                 std::to_string(fn->params.size()) + " args, got " +
                                 std::to_string(args.size()) + " at line " +
                                 std::to_string(line));

    std::unordered_map<std::string, std::string> frame;
    for (size_t i = 0; i < args.size(); ++i) frame[fn->params[i]] = args[i];
    scopes.push_back(frame);

    std::string dummy;
    std::string returnVal = "0";

    try {
        for (auto& s : fn->body) {
            if (s->kind == StmtKind::Return) {
                throw ReturnSignal{ s->expr ? eval(s->expr) : "0" };
            }
            exec(s, dummy);
        }
    } catch (ReturnSignal& rs) {
        returnVal = rs.value;
    } catch (...) {
        scopes.pop_back();
        throw;
    }

    scopes.pop_back();
    return returnVal;
}

void Interpreter::exec(const StmtPtr& s, std::string& out) {
    if (!s) return;

    switch (s->kind) {
        case StmtKind::Decl: {
            std::string v = s->expr ? eval(s->expr) : "0";
            defineVar(s->name, v);
            break;
        }
        case StmtKind::Assign: {
            std::string v = eval(s->expr);
            std::string* slot = lookupVar(s->name);
            if (slot) *slot = v;
            else defineVar(s->name, v);
            break;
        }
        case StmtKind::Print:
            out += eval(s->expr) + "\n";
            break;
        case StmtKind::ExprStmt:
            eval(s->expr);
            break;
        case StmtKind::If: {
            std::string c = eval(s->expr);
            if (toNum(c) != 0) exec(s->thenB, out);
            else if (s->elseB) exec(s->elseB, out);
            break;
        }
        case StmtKind::While: {
            while (toNum(eval(s->expr)) != 0)
                for (auto& b : s->body) exec(b, out);
            break;
        }
        case StmtKind::Block:
            for (auto& b : s->body) exec(b, out);
            break;
        case StmtKind::FuncDecl:
            funcs[s->name] = s;
            break;
        case StmtKind::Return:
            throw ReturnSignal{ s->expr ? eval(s->expr) : "0" };
    }
}

void Interpreter::run(const std::vector<StmtPtr>& prog, std::string& out) {
    // Pass 1: register all functions so forward references work
    for (auto& s : prog)
        if (s->kind == StmtKind::FuncDecl) funcs[s->name] = s;

    // Pass 2: execute top-level statements
    try {
        for (auto& s : prog) {
            if (s->kind == StmtKind::FuncDecl) continue;  // already registered
            exec(s, out);
        }
    } catch (ReturnSignal&) {
        // top-level return ignored
    }
}
