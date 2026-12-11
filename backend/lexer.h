#pragma once
#include "ast.h"
#include <vector>
#include <string>

class Lexer {
public:
    explicit Lexer(const std::string& src);
    std::vector<Token> tokenize();
private:
    std::string src;
    size_t pos = 0;
    int line = 1;
    int col = 1;

    char peek(int off = 0) const;
    char advance();
    void skipWhitespaceAndComments();
    Token number();
    Token stringLit();
    Token identOrKeyword();
};
