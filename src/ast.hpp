#pragma once
#include <memory>
#include <string>
#include <vector>
#include <utility>

namespace logos {

struct Expr;
struct Stmt;
struct Algorithm;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using AlgoPtr = std::unique_ptr<Algorithm>;

enum class ExprKind {
    NUMBER, STRING, IDENT, MEMBER, CALL,
    VERUM_LIT, FALSUM_LIT, DUBIUM_LIT,
    BINARY, UNARY
};

enum class BinOp { AND, OR, EQ, NEQ, LT, GT, LE, GE };
enum class UnOp { NOT };

struct CallArg {
    std::string name;
    ExprPtr value;
    CallArg();
    ~CallArg();
    CallArg(CallArg&&) noexcept;
    CallArg& operator=(CallArg&&) noexcept;
};

struct Expr {
    ExprKind kind;
    int line, col;
    std::string number_value;
    std::string unit;
    std::string string_value;
    std::string ident_name;
    BinOp bin_op = BinOp::AND;
    UnOp un_op = UnOp::NOT;
    ExprPtr left, right, operand;
    std::vector<CallArg> args;
    Expr(ExprKind k, int l, int c);
    ~Expr();
};

enum class StmtKind { VAR_DECL, SI, PRO, REDDERE, EXPR_STMT };

struct Stmt {
    StmtKind kind;
    int line, col;
    std::string var_name;
    std::string var_type;
    ExprPtr var_init;
    ExprPtr si_cond;
    std::vector<StmtPtr> si_then;
    std::vector<StmtPtr> si_else;
    std::string pro_var;
    ExprPtr pro_from, pro_to;
    std::vector<StmtPtr> pro_body;
    ExprPtr expr;
    Stmt(StmtKind k, int l, int c);
    ~Stmt();
};

enum class Effect { NONE, PURUS, PHYSICUS, SPECULATIVUS };

struct Algorithm {
    std::string name;
    std::vector<std::pair<std::string, std::string>> params;
    std::string return_type;
    Effect effect = Effect::NONE;
    std::vector<ExprPtr> contracts;
    std::vector<StmtPtr> body;
    int line, col;
    Algorithm();
    ~Algorithm();
};

struct Program {
    std::vector<AlgoPtr> algorithms;
    ~Program();
};

}  // namespace logos
