#include "lexer.hpp"
#include <unordered_map>

static bool isAsciiAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
static bool isAsciiDigit(char c) {
    return c >= '0' && c <= '9';
}

static const std::unordered_map<std::string, TokenType> KEYWORDS = {
    {"ALGORITHMUS", TokenType::ALGORITHMUS},
    {"VARIABILIS", TokenType::VARIABILIS},
    {"INITIUM", TokenType::INITIUM},
    {"FINIS", TokenType::FINIS},
    {"SI", TokenType::SI},
    {"TUNC", TokenType::TUNC},
    {"ALITER", TokenType::ALITER},
    {"FINIS_SI", TokenType::FINIS_SI},
    {"PRO", TokenType::PRO},
    {"QUOQUE", TokenType::QUOQUE},
    {"FACERE", TokenType::FACERE},
    {"FINIS_PRO", TokenType::FINIS_PRO},
    {"IN", TokenType::IN},
    {"REDDERE", TokenType::REDDERE},
    {"SCRIBERE", TokenType::SCRIBERE},
    {"LEGERE", TokenType::LEGERE},
    {"NICHIL", TokenType::NICHIL},
    {"MINA", TokenType::MINA},
    {"DECIDERE_HUMANO", TokenType::DECIDERE_HUMANO},
    {"LUDERE", TokenType::LUDERE},
    {"APPARATUS", TokenType::APPARATUS},
    {"NUMERUS", TokenType::NUMERUS},
    {"LOGICUS", TokenType::LOGICUS},
    {"DUBIUM", TokenType::DUBIUM},
    {"ARBOR", TokenType::ARBOR},
    {"PLANUS", TokenType::PLANUS},
    {"VERUM", TokenType::VERUM},
    {"FALSUM", TokenType::FALSUM},
    {"effectus", TokenType::EFFECTUS},
    {"requirit", TokenType::REQUIRIT},
    {"promittit", TokenType::PROMITTIT},
    {"PURUS", TokenType::PURUS},
    {"PHYSICUS", TokenType::PHYSICUS},
    {"SPECULATIVUS", TokenType::SPECULATIVUS},
};

Lexer::Lexer(const std::string& source) : source_(source) {}

char Lexer::peek(size_t offset) const {
    if (pos_ + offset >= source_.size()) return '\0';
    return source_[pos_ + offset];
}

char Lexer::advance() {
    char c = source_[pos_++];
    if (c == '\n') { line_++; col_ = 1; }
    else { col_++; }
    return c;
}

void Lexer::reportError(const std::string& msg, int line, int col) {
    if (error_.empty()) {
        error_ = "Erro léxico linha " + std::to_string(line) +
                 ", coluna " + std::to_string(col) + ": " + msg;
    }
}

void Lexer::skipWhitespaceAndComments() {
    while (pos_ < source_.size()) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
        } else if (c == '(' && peek(1) == '*') {
            int startLine = line_, startCol = col_;
            advance(); advance();
            bool closed = false;
            while (pos_ < source_.size()) {
                if (peek() == '*' && peek(1) == ')') {
                    advance(); advance();
                    closed = true;
                    break;
                }
                advance();
            }
            if (!closed) reportError("comentário não fechado", startLine, startCol);
        } else {
            break;
        }
    }
}

Token Lexer::makeToken(TokenType type, const std::string& lexeme, int line, int col) {
    return Token{type, lexeme, line, col};
}

Token Lexer::scanIdentifier(int line, int col) {
    std::string lexeme;
    while (pos_ < source_.size() && isAsciiAlpha(peek())) {
        lexeme += advance();
    }
    auto it = KEYWORDS.find(lexeme);
    if (it != KEYWORDS.end()) {
        return makeToken(it->second, lexeme, line, col);
    }
    return makeToken(TokenType::IDENT, lexeme, line, col);
}

Token Lexer::scanNumber(int line, int col) {
    std::string lexeme;
    while (pos_ < source_.size() && isAsciiDigit(peek())) {
        lexeme += advance();
    }
    return makeToken(TokenType::NUMBER, lexeme, line, col);
}

Token Lexer::scanString(int line, int col) {
    std::string lexeme;
    lexeme += advance();
    bool closed = false;
    while (pos_ < source_.size()) {
        char c = peek();
        if (c == '\\') {
            lexeme += advance();
            if (pos_ < source_.size()) lexeme += advance();
        } else if (c == '"') {
            lexeme += advance();
            closed = true;
            break;
        } else {
            lexeme += advance();
        }
    }
    if (!closed) reportError("string não terminada", line, col);
    return makeToken(TokenType::STRING, lexeme, line, col);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    if (source_.size() >= 3 &&
        static_cast<unsigned char>(source_[0]) == 0xEF &&
        static_cast<unsigned char>(source_[1]) == 0xBB &&
        static_cast<unsigned char>(source_[2]) == 0xBF) {
        pos_ = 3;
    }

    while (pos_ < source_.size()) {
        skipWhitespaceAndComments();
        if (pos_ >= source_.size()) break;

        int line = line_, col = col_;
        char c = peek();

        if (isAsciiAlpha(c)) { tokens.push_back(scanIdentifier(line, col)); continue; }
        if (isAsciiDigit(c)) { tokens.push_back(scanNumber(line, col)); continue; }
        if (c == '"') { tokens.push_back(scanString(line, col)); continue; }

        unsigned char uc = static_cast<unsigned char>(c);

        if (uc == 0xE2) {
            unsigned char b1 = static_cast<unsigned char>(peek(1));
            unsigned char b2 = static_cast<unsigned char>(peek(2));
            TokenType t;
            bool matched = true;
            if (b1 == 0x88 && b2 == 0xA7) t = TokenType::AND;
            else if (b1 == 0x88 && b2 == 0xA8) t = TokenType::OR;
            else if (b1 == 0x89 && b2 == 0xA0) t = TokenType::NEQ;
            else if (b1 == 0x86 && b2 == 0x92) t = TokenType::ARROW;
            else if (b1 == 0x89 && b2 == 0xA4) t = TokenType::LE;
            else if (b1 == 0x89 && b2 == 0xA5) t = TokenType::GE;
            else matched = false;
            if (matched) {
                std::string lex;
                lex += advance(); lex += advance(); lex += advance();
                tokens.push_back(makeToken(t, lex, line, col));
                continue;
            }
            reportError("sequência UTF-8 não reconhecida", line, col);
            advance();
            continue;
        }
        if (uc == 0xC2) {
            unsigned char b1 = static_cast<unsigned char>(peek(1));
            if (b1 == 0xAC) {
                std::string lex;
                lex += advance(); lex += advance();
                tokens.push_back(makeToken(TokenType::NOT, lex, line, col));
                continue;
            }
            reportError("sequência UTF-8 não reconhecida", line, col);
            advance();
            continue;
        }

        switch (c) {
            case ':':
                advance();
                if (peek() == '=') { advance(); tokens.push_back(makeToken(TokenType::ASSIGN, ":=", line, col)); }
                else tokens.push_back(makeToken(TokenType::COLON, ":", line, col));
                break;
            case '-':
                advance();
                if (peek() == '>') { advance(); tokens.push_back(makeToken(TokenType::ARROW, "->", line, col)); }
                else reportError("'-' inesperado (esperava '->')", line, col);
                break;
            case '=': advance(); tokens.push_back(makeToken(TokenType::EQ, "=", line, col)); break;
            case '!':
                advance();
                if (peek() == '=') { advance(); tokens.push_back(makeToken(TokenType::NEQ, "!=", line, col)); }
                else tokens.push_back(makeToken(TokenType::NOT, "!", line, col));
                break;
            case '<':
                advance();
                if (peek() == '=') { advance(); tokens.push_back(makeToken(TokenType::LE, "<=", line, col)); }
                else tokens.push_back(makeToken(TokenType::LT, "<", line, col));
                break;
            case '>':
                advance();
                if (peek() == '=') { advance(); tokens.push_back(makeToken(TokenType::GE, ">=", line, col)); }
                else tokens.push_back(makeToken(TokenType::GT, ">", line, col));
                break;
            case '.':
                advance();
                if (peek() == '.') { advance(); tokens.push_back(makeToken(TokenType::DOTDOT, "..", line, col)); }
                else tokens.push_back(makeToken(TokenType::DOT, ".", line, col));
                break;
            case '(': advance(); tokens.push_back(makeToken(TokenType::LPAREN, "(", line, col)); break;
            case ')': advance(); tokens.push_back(makeToken(TokenType::RPAREN, ")", line, col)); break;
            case '{': advance(); tokens.push_back(makeToken(TokenType::LBRACE, "{", line, col)); break;
            case '}': advance(); tokens.push_back(makeToken(TokenType::RBRACE, "}", line, col)); break;
            case '[': advance(); tokens.push_back(makeToken(TokenType::LBRACKET, "[", line, col)); break;
            case ']': advance(); tokens.push_back(makeToken(TokenType::RBRACKET, "]", line, col)); break;
            case ',': advance(); tokens.push_back(makeToken(TokenType::COMMA, ",", line, col)); break;
            case ';': advance(); tokens.push_back(makeToken(TokenType::SEMICOLON, ";", line, col)); break;
            default:
                reportError(std::string("caractere inesperado: '") + c + "'", line, col);
                advance();
                break;
        }
    }
    tokens.push_back(makeToken(TokenType::EOF_TOKEN, "", line_, col_));
    return tokens;
}
