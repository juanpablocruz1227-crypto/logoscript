#include "ast.hpp"
namespace logos {
CallArg::CallArg() = default;
CallArg::~CallArg() = default;
CallArg::CallArg(CallArg&&) noexcept = default;
CallArg& CallArg::operator=(CallArg&&) noexcept = default;
Expr::Expr(ExprKind k, int l, int c) : kind(k), line(l), col(c) {}
Expr::~Expr() = default;
Stmt::Stmt(StmtKind k, int l, int c) : kind(k), line(l), col(c) {}
Stmt::~Stmt() = default;
Algorithm::Algorithm() = default;
Algorithm::~Algorithm() = default;
Program::~Program() = default;
}
