#pragma once
#include "ast.h"
#include <string>
#include <unordered_map>
#include <vector>

struct ReturnSignal {
    std::string value;
};

class Interpreter {
public:
    explicit Interpreter(const std::string& input);
    void run(const std::vector<StmtPtr>& prog, std::string& out);

private:
    std::string input;
    size_t inputPos = 0;

    // Function table: name -> AST node (params + body stored in it)
    std::unordered_map<std::string, StmtPtr> funcs;

    // Call stack of local variable scopes
    std::vector<std::unordered_map<std::string, std::string>> scopes;

    std::string readInputLine();
    std::string* lookupVar(const std::string& name);
    void defineVar(const std::string& name, const std::string& val);

    std::string eval(const ExprPtr& e);
    std::string callFunction(const std::string& name, std::vector<std::string> args, int line);
    void exec(const StmtPtr& s, std::string& out);
};
