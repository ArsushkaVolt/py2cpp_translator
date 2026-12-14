#ifndef SEMA_HPP
#define SEMA_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include "ast.hpp"
#include "diag.hpp"

struct Scope {
    std::unordered_map<std::string, Symbol> symbols;
    Scope* parent = nullptr;

    explicit Scope(Scope* p = nullptr) : parent(p) {}

    Symbol* lookup_local(const std::string& name) {
        auto it = symbols.find(name);
        return (it != symbols.end()) ? &it->second : nullptr;
    }

    Symbol* lookup(const std::string& name) {
        if (auto* s = lookup_local(name)) return s;
        return parent ? parent->lookup(name) : nullptr;
    }
};

class SemanticAnalyzer {
public:
    bool analyze(Node* root);

    const std::unordered_map<std::string, Symbol>& get_global_symbols() const {
        return global_scope.symbols;
    }

private:
    Scope global_scope;
    Scope* current_scope = &global_scope;
    Symbol* current_function = nullptr;

    void enter_scope();
    void exit_scope();

    void check_stmt(Node* node);
    VarType check_expr(Node* node);

    static std::string type_to_str(VarType t);
    static bool is_numeric(VarType t);
    static VarType unify_numeric(VarType a, VarType b);
};

#endif
