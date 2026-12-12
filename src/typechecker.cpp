#include "typechecker.hpp"

namespace logos {

static std::string type_name(TypeKind k) {
    switch (k) {
        case TypeKind::NUMERUS: return "NUMERUS";
        case TypeKind::LOGICUS: return "LOGICUS";
        case TypeKind::DUBIUM: return "DUBIUM";
        case TypeKind::PLANUS: return "PLANUS";
        case TypeKind::ARBOR: return "ARBOR";
        case TypeKind::NICHIL: return "NICHIL";
        case TypeKind::STRING: return "STRING";
        case TypeKind::UNKNOWN: return "UNKNOWN";
    }
    return "?";
}

TypeChecker::TypeChecker(const Program* prog) : prog_(prog) {}

void TypeChecker::set_error(int line, const std::string& msg) {
    if (error_.empty()) {
        error_ = msg;
        error_line_ = line;
    }
}

Type TypeChecker::type_from_string(const std::string& s) {
    if (s == "NUMERUS") return {TypeKind::NUMERUS};
    if (s == "LOGICUS") return {TypeKind::LOGICUS};
    if (s == "DUBIUM") return {TypeKind::DUBIUM};
    if (s == "PLANUS") return {TypeKind::PLANUS};
    if (s == "ARBOR") return {TypeKind::ARBOR};
    if (s == "NICHIL") return {TypeKind::NICHIL};
    return {TypeKind::UNKNOWN};
}

bool TypeChecker::is_compatible(Type expected, Type actual) {
    if (actual.kind == TypeKind::UNKNOWN) return true;
    if (expected.kind == TypeKind::UNKNOWN) return true;
    if (expected.kind == actual.kind) return true;
    if (expected.kind == TypeKind::DUBIUM && actual.kind == TypeKind::LOGICUS) return true;
    return false;
}

bool TypeChecker::check() {
    for (auto& a : prog_->algorithms) {
        if (!check_algorithm(a.get())) return false;
    }
    return error_.empty();
}

bool TypeChecker::check_algorithm(const Algorithm* a) {
    vars_.clear();
    trusted_vars_.clear();
    current_return_type_ = a->return_type;
    for (auto& p : a->params) vars_[p.first] = type_from_string(p.second);
    for (auto& st : a->body) if (!check_stmt(st.get())) return false;
    return true;
}

Type TypeChecker::check_expr(const Expr* e) {
    if (!e) return {TypeKind::NICHIL};
    switch (e->kind) {
        case ExprKind::NUMBER: return {TypeKind::NUMERUS};
        case ExprKind::STRING: return {TypeKind::STRING};
        case ExprKind::VERUM_LIT:
        case ExprKind::FALSUM_LIT: return {TypeKind::LOGICUS};
        case ExprKind::DUBIUM_LIT: return {TypeKind::DUBIUM};
        case ExprKind::IDENT: {
            auto it = vars_.find(e->ident_name);
            if (it == vars_.end()) return {TypeKind::UNKNOWN};
            return it->second;
        }
        case ExprKind::MEMBER: {
            auto it = vars_.find(e->ident_name);
            if (it != vars_.end()) return it->second;
            return {TypeKind::UNKNOWN};
        }
        case ExprKind::CALL: {
            if (e->ident_name == "DECIDERE_HUMANO") {
                if (e->args.size() != 2) {
                    set_error(e->line, "DECIDERE_HUMANO requer 2 argumentos, recebeu " + std::to_string(e->args.size()));
                    return {TypeKind::UNKNOWN};
                }
                Type t0 = check_expr(e->args[0].value.get());
                if (t0.kind != TypeKind::DUBIUM && t0.kind != TypeKind::UNKNOWN) {
                    set_error(e->line, "DECIDERE_HUMANO: 1o argumento deve ser DUBIUM, recebeu " + type_name(t0.kind));
                }
                Type t1 = check_expr(e->args[1].value.get());
                if (t1.kind != TypeKind::STRING && t1.kind != TypeKind::UNKNOWN) {
                    set_error(e->line, "DECIDERE_HUMANO: 2o argumento deve ser STRING");
                }
                if (e->args[0].value->kind == ExprKind::IDENT) {
                    trusted_vars_.insert(e->args[0].value->ident_name);
                }
                return {TypeKind::LOGICUS};
            }
            if (e->ident_name == "LUDERE") {
                for (auto& arg : e->args) check_expr(arg.value.get());
                return {TypeKind::DUBIUM};
            }
            if (e->ident_name == "MINA" || e->ident_name == "SCRIBERE") {
                for (auto& arg : e->args) check_expr(arg.value.get());
                return {TypeKind::NICHIL};
            }
            if (e->ident_name.rfind("APPARATUS.", 0) == 0) {
                for (auto& arg : e->args) {
                    Type t = check_expr(arg.value.get());
                    if (arg.value->kind == ExprKind::IDENT && trusted_vars_.count(arg.value->ident_name)) continue;
                    if (t.kind == TypeKind::DUBIUM) {
                        set_error(e->line, "DUBIUM passado a chamada PHYSICUS (" + e->ident_name + ") sem DECIDERE");
                    }
                }
                return {TypeKind::NICHIL};
            }
            bool tainted = false;
            for (auto& arg : e->args) {
                Type t = check_expr(arg.value.get());
                if (t.kind == TypeKind::DUBIUM) tainted = true;
            }
            return tainted ? Type{TypeKind::DUBIUM} : Type{TypeKind::UNKNOWN};
        }
        case ExprKind::BINARY: {
            Type l = check_expr(e->left.get());
            Type r = check_expr(e->right.get());
            if (e->bin_op == BinOp::AND || e->bin_op == BinOp::OR) {
                if (l.kind == TypeKind::UNKNOWN || r.kind == TypeKind::UNKNOWN) return {TypeKind::UNKNOWN};
                if (l.kind == TypeKind::LOGICUS && r.kind == TypeKind::LOGICUS) return {TypeKind::LOGICUS};
                if (l.kind == TypeKind::DUBIUM || r.kind == TypeKind::DUBIUM) return {TypeKind::DUBIUM};
                set_error(e->line, "AND/OR requer LOGICUS ou DUBIUM, recebeu " + type_name(l.kind) + " e " + type_name(r.kind));
                return {TypeKind::UNKNOWN};
            }
            return {TypeKind::LOGICUS};
        }
        case ExprKind::UNARY: {
            Type t = check_expr(e->operand.get());
            if (t.kind == TypeKind::NUMERUS || t.kind == TypeKind::STRING) {
                set_error(e->line, "NOT requer LOGICUS ou DUBIUM");
            }
            return t;
        }
    }
    return {TypeKind::UNKNOWN};
}

bool TypeChecker::check_stmt(const Stmt* s) {
    switch (s->kind) {
        case StmtKind::VAR_DECL: {
            Type declared = type_from_string(s->var_type);
            Type init = check_expr(s->var_init.get());
            if (init.kind != TypeKind::UNKNOWN && declared.kind != TypeKind::UNKNOWN) {
                if (!is_compatible(declared, init)) {
                    set_error(s->line, "tipo incompativel: " + type_name(declared.kind) + " := " + type_name(init.kind));
                    return false;
                }
            }
            vars_[s->var_name] = declared;
            break;
        }
        case StmtKind::SI: {
            Type cond = check_expr(s->si_cond.get());
            if (cond.kind == TypeKind::DUBIUM) {
                set_error(s->line, "SI exige LOGICUS, recebeu DUBIUM (use DECIDERE_HUMANO)");
                return false;
            }
            if (cond.kind != TypeKind::LOGICUS && cond.kind != TypeKind::UNKNOWN) {
                set_error(s->line, "SI exige LOGICUS, recebeu " + type_name(cond.kind));
                return false;
            }
            for (auto& st : s->si_then) if (!check_stmt(st.get())) return false;
            for (auto& st : s->si_else) if (!check_stmt(st.get())) return false;
            break;
        }
        case StmtKind::PRO: {
            vars_[s->pro_var] = {TypeKind::NUMERUS};
            check_expr(s->pro_from.get());
            check_expr(s->pro_to.get());
            for (auto& st : s->pro_body) if (!check_stmt(st.get())) return false;
            break;
        }
        case StmtKind::REDDERE: {
            Type t = check_expr(s->expr.get());
            Type expected = type_from_string(current_return_type_);
            if (t.kind != TypeKind::UNKNOWN && expected.kind != TypeKind::UNKNOWN) {
                if (!is_compatible(expected, t)) {
                    set_error(s->line, "REDDERE incompativel: esperado " + type_name(expected.kind) + ", recebeu " + type_name(t.kind));
                    return false;
                }
            }
            break;
        }
        case StmtKind::EXPR_STMT: {
            check_expr(s->expr.get());
            break;
        }
    }
    return true;
}

}
