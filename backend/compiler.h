#pragma once
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "interpreter.h"
#include "json.h"
#include <sstream>

inline std::string compileBanglish(const std::string& code, const std::string& input) {
    try {
        Lexer lx(code);
        auto toks = lx.tokenize();

        std::string tokJson = "[";
        for (size_t i = 0; i < toks.size(); ++i) {
            if (i) tokJson += ",";
            tokJson += "{\"type\":" + std::to_string((int)toks[i].type) +
                       ",\"text\":\"" + jsonEscape(toks[i].text) +
                       "\",\"line\":" + std::to_string(toks[i].line) +
                       ",\"col\":" + std::to_string(toks[i].col) + "}";
        }
        tokJson += "]";

        Parser p(toks);
        auto ast = p.parseProgram();

        SemanticAnalyzer sa;
        sa.analyze(ast);

        Interpreter it(input);
        std::string output;
        it.run(ast, output);

        return "{\"success\":true,\"tokens\":" + tokJson +
               ",\"output\":\"" + jsonEscape(output) + "\"}";

    } catch (const std::exception& e) {
        return std::string("{\"success\":false,\"error\":\"") +
               jsonEscape(e.what()) + "\"}";
    }
}
