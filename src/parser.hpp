#pragma once
#include "ast.hpp"
#include "lexer.hpp"
#include <vector>

namespace logos {

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::unique_ptr<Program> parse_program();
    bool hasError() const { return !error_.empty(); }
    const std::string& errorMessage() const { return error_; }
    int errorLine() const { return error_line_; }

private:
    std::vector<Token> tokens_;
    size_t pos_ = 0;
    std::string error_;
    int error_line_ = 0;

    const Token& peek(int offset = 0) const;
    const Token& current() const { return peek(0); }
    Token consume();
    bool check(TokenType t) const;
    bool match(TokenType t);
    const Token& expect(TokenType t, const char* what);

    AlgoPtr parse_algorithm();
    StmtPtr parse_stmt();
    StmtPtr parse_var_decl();
    StmtPtr parse_si();
    StmtPtr parse_pro();
    StmtPtr parse_reddere();
    StmtPtr parse_expr_stmt();
    ExprPtr parse_expr();
    ExprPtr parse_or();
    ExprPtr parse_and();
    ExprPtr parse_cmp();
    ExprPtr parse_unary();
    ExprPtr parse_postfix();
    ExprPtr parse_primary();
    std::vector<CallArg> parse_args();
    std::string parse_type();
    Effect parse_effect();
};

}
