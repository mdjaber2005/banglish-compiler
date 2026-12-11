#include "lexer.h"
#include <cctype>
#include <unordered_set>
#include <stdexcept>

static const std::unordered_set<std::string> KEYWORDS = {
    "dhoro", "likho", "poro", "jodi", "nahole", "jotokkhon",
    "kaj", "ferot", "ghurao", "sotti", "mittha"
};

Lexer::Lexer(const std::string& s) : src(s) {}

char Lexer::peek(int off) const {
    size_t i = pos + off;
    return i < src.size() ? src[i] : '\0';
}

char Lexer::advance() {
    char c = src[pos++];
    if (c == '\n') { line++; col = 1; } else col++;
    return c;
}

void Lexer::skipWhitespaceAndComments() {
    while (pos < src.size()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { advance(); continue; }
        if (c == '/' && peek(1) == '/') {
            while (pos < src.size() && peek() != '\n') advance();
            continue;
        }
        break;
    }
}

Token Lexer::number() {
    int l = line, c0 = col;
    std::string t;
    while (isdigit((unsigned char)peek()) || peek() == '.') t += advance();
    return {TokType::NUMBER, t, l, c0};
}

Token Lexer::stringLit() {
    int l = line, c0 = col;
    advance();
    std::string t;
    while (pos < src.size() && peek() != '"') {
        if (peek() == '\n')
            throw std::runtime_error("Lexer Error: unterminated string at line " + std::to_string(l));
        t += advance();
    }
    if (pos >= src.size())
        throw std::runtime_error("Lexer Error: unterminated string at line " + std::to_string(l));
    advance();
    return {TokType::STRING, t, l, c0};
}

Token Lexer::identOrKeyword() {
    int l = line, c0 = col;
    std::string t;
    while (isalnum((unsigned char)peek()) || peek() == '_') t += advance();
    return {KEYWORDS.count(t) ? TokType::KEYWORD : TokType::IDENT, t, l, c0};
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> out;
    while (true) {
        skipWhitespaceAndComments();
        if (pos >= src.size()) { out.push_back({TokType::END, "", line, col}); break; }

        int l = line, c0 = col;
        char c = peek();

        if (isdigit((unsigned char)c)) { out.push_back(number()); continue; }
        if (c == '"') { out.push_back(stringLit()); continue; }
        if (isalpha((unsigned char)c) || c == '_') { out.push_back(identOrKeyword()); continue; }

        if ((c == '=' && peek(1) == '=') || (c == '!' && peek(1) == '=') ||
            (c == '<' && peek(1) == '=') || (c == '>' && peek(1) == '=') ||
            (c == '&' && peek(1) == '&') || (c == '|' && peek(1) == '|')) {
            std::string t;
            t += advance();
            t += advance();
            out.push_back({TokType::OP, t, l, c0});
            continue;
        }

        if (std::string("+-*/%<>!=(){},;").find(c) != std::string::npos) {
            out.push_back({TokType::OP, std::string(1, advance()), l, c0});
            continue;
        }

        throw std::runtime_error("Lexer Error: unknown character '" + std::string(1, c) +
                                 "' at line " + std::to_string(l) +
                                 ", column " + std::to_string(c0));
    }
    return out;
}
