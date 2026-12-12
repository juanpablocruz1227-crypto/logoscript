#pragma once
#include "ast.hpp"
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace logos {

enum class TypeKind {
    NUMERUS, LOGICUS, DUBIUM, PLANUS, ARBOR, NICHIL, STRING, UNKNOWN
};

struct Type {
    TypeKind kind;
};

class TypeChecker {
public:
    explicit TypeChecker(const Program* prog);
    bool check();
    bool hasError() const { return !error_.empty(); }
    const std::string& errorMessage() const { return error_; }
    int errorLine() const { return error_line_; }

private:
    const Program* prog_;
    std::unordered_map<std::string, Type> vars_;
    std::unordered_set<std::string> trusted_vars_;
    std::string current_return_type_;
    std::string error_;
    int error_line_ = 0;

    bool check_algorithm(const Algorithm* a);
    bool check_stmt(const Stmt* s);
    Type check_expr(const Expr* e);
    Type type_from_string(const std::string& s);
    bool is_compatible(Type expected, Type actual);
    void set_error(int line, const std::string& msg);
};

}
