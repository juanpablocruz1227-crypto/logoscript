#pragma once
#include <string>
#include <vector>

enum class TokenType {
    NUMBER, STRING, IDENT,
    ALGORITHMUS, VARIABILIS, INITIUM, FINIS, SI, TUNC, ALITER, FINIS_SI,
    PRO, QUOQUE, FACERE, FINIS_PRO, IN, REDDERE, SCRIBERE, LEGERE, NICHIL,
    MINA, DECIDERE_HUMANO, LUDERE, APPARATUS,
    NUMERUS, LOGICUS, DUBIUM, ARBOR, PLANUS,
    VERUM, FALSUM,
    EFFECTUS, REQUIRIT, PROMITTIT, PURUS, PHYSICUS, SPECULATIVUS,
    ASSIGN, ARROW, AND, OR, NOT, EQ, NEQ, LT, GT, LE, GE, DOTDOT,
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACKET, RBRACKET,
    COMMA, SEMICOLON, COLON, DOT,
    EOF_TOKEN, ERROR
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

class Lexer {
public:
    explicit Lexer(const std::string& source);
    std::vector<Token> tokenize();
    bool hasError() const { return !error_.empty(); }
    const std::string& errorMessage() const { return error_; }

private:
    std::string source_;
    size_t pos_ = 0;
    int line_ = 1;
    int col_ = 1;
    std::string error_;

    char peek(size_t offset = 0) const;
    char advance();
    void skipWhitespaceAndComments();
    Token makeToken(TokenType type, const std::string& lexeme, int line, int col);
    Token scanIdentifier(int line, int col);
    Token scanNumber(int line, int col);
    Token scanString(int line, int col);
    void reportError(const std::string& msg, int line, int col);
};
