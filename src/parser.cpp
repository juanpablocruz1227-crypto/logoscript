#include "parser.hpp"
#include <stdexcept>

namespace logos {

namespace {
struct ParseError { std::string msg; int line; };
[[noreturn]] void fail(const Token& tok, const std::string& msg) {
    throw ParseError{msg, tok.line};
}
}

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

const Token& Parser::peek(int offset) const {
    size_t idx = pos_ + offset;
    if (idx >= tokens_.size()) return tokens_.back();
    return tokens_[idx];
}

Token Parser::consume() {
    if (pos_ >= tokens_.size()) return tokens_.back();
    return tokens_[pos_++];
}

bool Parser::check(TokenType t) const { return current().type == t; }

bool Parser::match(TokenType t) {
    if (check(t)) { consume(); return true; }
    return false;
}

const Token& Parser::expect(TokenType t, const char* what) {
    if (!check(t)) {
        fail(current(), std::string("esperava ") + what + ", encontrou '" + current().lexeme + "'");
    }
    const Token& tok = tokens_[pos_];
    pos_++;
    return tok;
}

std::unique_ptr<Program> Parser::parse_program() {
    try {
        auto prog = std::make_unique<Program>();
        while (!check(TokenType::EOF_TOKEN)) {
            prog->algorithms.push_back(parse_algorithm());
        }
        return prog;
    } catch (const ParseError& e) {
        error_ = e.msg;
        error_line_ = e.line;
        return nullptr;
    }
}

AlgoPtr Parser::parse_algorithm() {
    const Token& kw = expect(TokenType::ALGORITHMUS, "ALGORITHMUS");
    auto algo = std::make_unique<Algorithm>();
    algo->line = kw.line;
    algo->col = kw.column;

    const Token& name = expect(TokenType::IDENT, "nome do algoritmo");
    algo->name = name.lexeme;

    expect(TokenType::LPAREN, "'('");
    if (!check(TokenType::RPAREN)) {
        do {
            const Token& pname = expect(TokenType::IDENT, "nome do parâmetro");
            expect(TokenType::COLON, "':'");
            std::string ptype = parse_type();
            algo->params.emplace_back(pname.lexeme, ptype);
        } while (match(TokenType::COMMA));
    }
    expect(TokenType::RPAREN, "')'");
    expect(TokenType::ARROW, "'->'");
    algo->return_type = parse_type();

    if (match(TokenType::EFFECTUS)) {
        algo->effect = parse_effect();
    }

    while (check(TokenType::REQUIRIT) || check(TokenType::PROMITTIT)) {
        consume();
        algo->contracts.push_back(parse_expr());
    }

    expect(TokenType::INITIUM, "INITIUM");
    while (!check(TokenType::FINIS) && !check(TokenType::EOF_TOKEN)) {
        algo->body.push_back(parse_stmt());
    }
    expect(TokenType::FINIS, "FINIS");
    return algo;
}

Effect Parser::parse_effect() {
    if (match(TokenType::PURUS)) return Effect::PURUS;
    if (match(TokenType::PHYSICUS)) return Effect::PHYSICUS;
    if (match(TokenType::SPECULATIVUS)) return Effect::SPECULATIVUS;
    fail(current(), "esperava PURUS, PHYSICUS ou SPECULATIVUS");
}

std::string Parser::parse_type() {
    if (check(TokenType::NUMERUS)) { consume(); return "NUMERUS"; }
    if (check(TokenType::LOGICUS)) { consume(); return "LOGICUS"; }
    if (check(TokenType::DUBIUM)) { consume(); return "DUBIUM"; }
    if (check(TokenType::ARBOR)) { consume(); return "ARBOR"; }
    if (check(TokenType::PLANUS)) { consume(); return "PLANUS"; }
    if (check(TokenType::NICHIL)) { consume(); return "NICHIL"; }
    fail(current(), "esperava um tipo");
}

StmtPtr Parser::parse_stmt() {
    if (check(TokenType::VARIABILIS)) return parse_var_decl();
    if (check(TokenType::SI)) return parse_si();
    if (check(TokenType::PRO)) return parse_pro();
    if (check(TokenType::REDDERE)) return parse_reddere();
    return parse_expr_stmt();
}

StmtPtr Parser::parse_var_decl() {
    const Token& kw = expect(TokenType::VARIABILIS, "VARIABILIS");
    auto s = std::make_unique<Stmt>(StmtKind::VAR_DECL, kw.line, kw.column);
    s->var_name = expect(TokenType::IDENT, "nome da variável").lexeme;
    expect(TokenType::COLON, "':'");
    s->var_type = parse_type();
    expect(TokenType::ASSIGN, "':='");
    s->var_init = parse_expr();
    return s;
}

StmtPtr Parser::parse_si() {
    const Token& kw = expect(TokenType::SI, "SI");
    auto s = std::make_unique<Stmt>(StmtKind::SI, kw.line, kw.column);
    s->si_cond = parse_expr();
    expect(TokenType::TUNC, "TUNC");
    while (!check(TokenType::ALITER) && !check(TokenType::FINIS_SI) && !check(TokenType::EOF_TOKEN)) {
        s->si_then.push_back(parse_stmt());
    }
    if (match(TokenType::ALITER)) {
        while (!check(TokenType::FINIS_SI) && !check(TokenType::EOF_TOKEN)) {
            s->si_else.push_back(parse_stmt());
        }
    }
    expect(TokenType::FINIS_SI, "FINIS_SI");
    return s;
}

StmtPtr Parser::parse_pro() {
    const Token& kw = expect(TokenType::PRO, "PRO");
    auto s = std::make_unique<Stmt>(StmtKind::PRO, kw.line, kw.column);
    expect(TokenType::QUOQUE, "QUOQUE");
    s->pro_var = expect(TokenType::IDENT, "variável do loop").lexeme;
    expect(TokenType::IN, "IN");
    s->pro_from = parse_expr();
    expect(TokenType::DOTDOT, "'..'");
    s->pro_to = parse_expr();
    expect(TokenType::FACERE, "FACERE");
    while (!check(TokenType::FINIS_PRO) && !check(TokenType::EOF_TOKEN)) {
        s->pro_body.push_back(parse_stmt());
    }
    expect(TokenType::FINIS_PRO, "FINIS_PRO");
    return s;
}

StmtPtr Parser::parse_reddere() {
    const Token& kw = expect(TokenType::REDDERE, "REDDERE");
    auto s = std::make_unique<Stmt>(StmtKind::REDDERE, kw.line, kw.column);
    s->expr = parse_expr();
    return s;
}

StmtPtr Parser::parse_expr_stmt() {
    const Token& tok = current();
    auto s = std::make_unique<Stmt>(StmtKind::EXPR_STMT, tok.line, tok.column);
    s->expr = parse_expr();
    return s;
}

ExprPtr Parser::parse_expr() { return parse_or(); }

ExprPtr Parser::parse_or() {
    auto left = parse_and();
    while (check(TokenType::OR)) {
        const Token& op = consume();
        auto right = parse_and();
        auto e = std::make_unique<Expr>(ExprKind::BINARY, op.line, op.column);
        e->bin_op = BinOp::OR;
        e->left = std::move(left);
        e->right = std::move(right);
        left = std::move(e);
    }
    return left;
}

ExprPtr Parser::parse_and() {
    auto left = parse_cmp();
    while (check(TokenType::AND)) {
        const Token& op = consume();
        auto right = parse_cmp();
        auto e = std::make_unique<Expr>(ExprKind::BINARY, op.line, op.column);
        e->bin_op = BinOp::AND;
        e->left = std::move(left);
        e->right = std::move(right);
        left = std::move(e);
    }
    return left;
}

ExprPtr Parser::parse_cmp() {
    auto left = parse_unary();
    while (true) {
        BinOp op;
        if (check(TokenType::EQ)) op = BinOp::EQ;
        else if (check(TokenType::NEQ)) op = BinOp::NEQ;
        else if (check(TokenType::LT)) op = BinOp::LT;
        else if (check(TokenType::GT)) op = BinOp::GT;
        else if (check(TokenType::LE)) op = BinOp::LE;
        else if (check(TokenType::GE)) op = BinOp::GE;
        else break;
        const Token& tok = consume();
        auto right = parse_unary();
        auto e = std::make_unique<Expr>(ExprKind::BINARY, tok.line, tok.column);
        e->bin_op = op;
        e->left = std::move(left);
        e->right = std::move(right);
        left = std::move(e);
    }
    return left;
}

ExprPtr Parser::parse_unary() {
    if (check(TokenType::NOT)) {
        const Token& op = consume();
        auto e = std::make_unique<Expr>(ExprKind::UNARY, op.line, op.column);
        e->un_op = UnOp::NOT;
        e->operand = parse_unary();
        return e;
    }
    return parse_postfix();
}

ExprPtr Parser::parse_postfix() {
    auto base = parse_primary();
    if (base->kind == ExprKind::IDENT) {
        std::string qualified = base->ident_name;
        while (check(TokenType::DOT)) {
            consume();
            const Token& member = expect(TokenType::IDENT, "nome do membro");
            qualified += "." + member.lexeme;
        }
        if (qualified != base->ident_name) {
            auto e = std::make_unique<Expr>(ExprKind::MEMBER, base->line, base->col);
            e->ident_name = qualified;
            base = std::move(e);
        }
    }
    if (check(TokenType::LPAREN)) {
        const Token& lp = consume();
        auto e = std::make_unique<Expr>(ExprKind::CALL, lp.line, lp.column);
        if (base->kind == ExprKind::IDENT || base->kind == ExprKind::MEMBER) {
            e->ident_name = base->ident_name;
        } else {
            fail(lp, "callee deve ser nome simples ou qualificado");
        }
        e->args = parse_args();
        expect(TokenType::RPAREN, "')'");
        return e;
    }
    return base;
}

std::vector<CallArg> Parser::parse_args() {
    std::vector<CallArg> args;
    if (check(TokenType::RPAREN)) return args;
    do {
        CallArg arg;
        if (check(TokenType::IDENT) && peek(1).type == TokenType::EQ) {
            arg.name = consume().lexeme;
            consume();
            arg.value = parse_expr();
        } else {
            arg.value = parse_expr();
        }
        args.push_back(std::move(arg));
    } while (match(TokenType::COMMA));
    return args;
}

ExprPtr Parser::parse_primary() {
    const Token& tok = current();
    if (check(TokenType::NUMBER)) {
        consume();
        auto e = std::make_unique<Expr>(ExprKind::NUMBER, tok.line, tok.column);
        e->number_value = tok.lexeme;
        if (check(TokenType::IDENT)) {
            e->unit = consume().lexeme;
        }
        return e;
    }
    if (check(TokenType::STRING)) {
        consume();
        auto e = std::make_unique<Expr>(ExprKind::STRING, tok.line, tok.column);
        e->string_value = tok.lexeme;
        return e;
    }
    if (check(TokenType::VERUM)) {
        consume();
        return std::make_unique<Expr>(ExprKind::VERUM_LIT, tok.line, tok.column);
    }
    if (check(TokenType::FALSUM)) {
        consume();
        return std::make_unique<Expr>(ExprKind::FALSUM_LIT, tok.line, tok.column);
    }
    if (check(TokenType::DUBIUM)) {
        consume();
        return std::make_unique<Expr>(ExprKind::DUBIUM_LIT, tok.line, tok.column);
    }
    if (check(TokenType::SCRIBERE) || check(TokenType::MINA) ||
        check(TokenType::DECIDERE_HUMANO) || check(TokenType::LUDERE) ||
        check(TokenType::APPARATUS) || check(TokenType::IDENT)) {
        consume();
        auto e = std::make_unique<Expr>(ExprKind::IDENT, tok.line, tok.column);
        e->ident_name = tok.lexeme;
        return e;
    }
    if (check(TokenType::LPAREN)) {
        consume();
        auto inner = parse_expr();
        expect(TokenType::RPAREN, "')'");
        return inner;
    }
    fail(tok, "esperava expressão, encontrou '" + tok.lexeme + "'");
}

}  // namespace logos
