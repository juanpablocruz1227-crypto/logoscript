#include "lexer.hpp"
#include "parser.hpp"
#include "ast.hpp"
#include "typechecker.hpp"
#include "planus.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace logos;

static void print_expr(const Expr* e, std::ostream& out, int indent) {
    std::string pad(indent, ' ');
    if (!e) { out << pad << "<null>\n"; return; }
    switch (e->kind) {
        case ExprKind::NUMBER: out << pad << "NUMBER(" << e->number_value << (e->unit.empty() ? "" : " " + e->unit) << ")\n"; break;
        case ExprKind::STRING: out << pad << "STRING(" << e->string_value << ")\n"; break;
        case ExprKind::IDENT: out << pad << "IDENT(" << e->ident_name << ")\n"; break;
        case ExprKind::MEMBER: out << pad << "MEMBER(" << e->ident_name << ")\n"; break;
        case ExprKind::CALL:
            out << pad << "CALL(" << e->ident_name << ") [\n";
            for (auto& arg : e->args) {
                out << pad << "  arg" << (arg.name.empty() ? "" : " " + arg.name) << ":\n";
                print_expr(arg.value.get(), out, indent + 4);
            }
            out << pad << "]\n";
            break;
        case ExprKind::VERUM_LIT: out << pad << "VERUM\n"; break;
        case ExprKind::FALSUM_LIT: out << pad << "FALSUM\n"; break;
        case ExprKind::DUBIUM_LIT: out << pad << "DUBIUM\n"; break;
        case ExprKind::BINARY:
            out << pad << "BINARY(";
            switch (e->bin_op) {
                case BinOp::AND: out << "AND"; break; case BinOp::OR: out << "OR"; break;
                case BinOp::EQ: out << "EQ"; break; case BinOp::NEQ: out << "NEQ"; break;
                case BinOp::LT: out << "LT"; break; case BinOp::GT: out << "GT"; break;
                case BinOp::LE: out << "LE"; break; case BinOp::GE: out << "GE"; break;
            }
            out << ")\n";
            print_expr(e->left.get(), out, indent + 2);
            print_expr(e->right.get(), out, indent + 2);
            break;
        case ExprKind::UNARY:
            out << pad << "UNARY(NOT)\n";
            print_expr(e->operand.get(), out, indent + 2);
            break;
    }
}

static void print_stmt(const Stmt* s, std::ostream& out, int indent) {
    std::string pad(indent, ' ');
    if (!s) { out << pad << "<null>\n"; return; }
    switch (s->kind) {
        case StmtKind::VAR_DECL:
            out << pad << "VAR " << s->var_name << " : " << s->var_type << " :=\n";
            print_expr(s->var_init.get(), out, indent + 2); break;
        case StmtKind::SI:
            out << pad << "SI\n"; print_expr(s->si_cond.get(), out, indent + 2);
            out << pad << "THEN [\n";
            for (auto& st : s->si_then) print_stmt(st.get(), out, indent + 2);
            out << pad << "]\n";
            if (!s->si_else.empty()) {
                out << pad << "ELSE [\n";
                for (auto& st : s->si_else) print_stmt(st.get(), out, indent + 2);
                out << pad << "]\n";
            }
            break;
        case StmtKind::PRO:
            out << pad << "PRO " << s->pro_var << " IN\n";
            print_expr(s->pro_from.get(), out, indent + 2);
            out << pad << "..\n";
            print_expr(s->pro_to.get(), out, indent + 2);
            out << pad << "DO [\n";
            for (auto& st : s->pro_body) print_stmt(st.get(), out, indent + 2);
            out << pad << "]\n"; break;
        case StmtKind::REDDERE:
            out << pad << "REDDERE\n"; print_expr(s->expr.get(), out, indent + 2); break;
        case StmtKind::EXPR_STMT:
            out << pad << "EXPR\n"; print_expr(s->expr.get(), out, indent + 2); break;
    }
}

static void print_ast(const Program* prog, std::ostream& out) {
    for (auto& algo : prog->algorithms) {
        out << "ALGORITHMUS " << algo->name << "(";
        for (size_t i = 0; i < algo->params.size(); i++) {
            if (i > 0) out << ", ";
            out << algo->params[i].first << " : " << algo->params[i].second;
        }
        out << ") -> " << algo->return_type << "\n  BODY [\n";
        for (auto& st : algo->body) print_stmt(st.get(), out, 4);
        out << "  ]\n";
    }
}

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "Uso: " << argv[0] << " <arq> [--dump] [--emit-planus <saida>]\n"; return 1; }
    std::ifstream file(argv[1], std::ios::binary);
    if (!file) { std::cerr << "Erro: nao abriu " << argv[1] << "\n"; return 1; }
    std::stringstream ss; ss << file.rdbuf();
    std::string source = ss.str();

    Lexer lexer(source);
    auto tokens = lexer.tokenize();
    if (lexer.hasError()) { std::cerr << lexer.errorMessage() << "\n"; return 1; }

    Parser parser(std::move(tokens));
    auto prog = parser.parse_program();
    if (parser.hasError()) { std::cerr << "Erro de sintaxe (linha " << parser.errorLine() << "): " << parser.errorMessage() << "\n"; return 1; }

    bool dump = false, emit_planus = false;
    std::string planus_out;
    for (int i = 2; i < argc; i++) {
        if (std::string(argv[i]) == "--dump") dump = true;
        else if (std::string(argv[i]) == "--emit-planus" && i + 1 < argc) { emit_planus = true; planus_out = argv[++i]; }
    }

    if (dump) print_ast(prog.get(), std::cout);

    TypeChecker tc(prog.get());
    if (!tc.check()) { std::cerr << "Erro de tipo (linha " << tc.errorLine() << "): " << tc.errorMessage() << "\n"; return 1; }

    if (emit_planus) {
        Planus p;
        p.program = argv[1];
        p.algorithms = (int)prog->algorithms.size();
        p.invariants = {"SI_DUBIUM_REJECTED", "DUBIUM_PHYSICUS_REJECTED", "TYPE_COMPATIBLE"};
        p.hash = compute_hash(p);
        p.signature = compute_signature(p);
        std::ofstream out(planus_out);
        if (!out) { std::cerr << "Erro: nao criou " << planus_out << "\n"; return 1; }
        out << serialize_planus(p);
        std::cout << "PLANUS: " << planus_out << "\n";
    }

    if (!dump && !emit_planus) std::cout << "OK: " << prog->algorithms.size() << " algoritmo(s), type check passou\n";
    return 0;
}
