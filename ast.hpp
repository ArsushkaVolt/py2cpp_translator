#ifndef AST_HPP
#define AST_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
#include <ostream>
#include "diag.hpp"

enum class VarType { UNKNOWN, INT, FLOAT, BOOL, VOID };

struct Symbol {
    std::string name;
    bool is_func = false;
    VarType type = VarType::UNKNOWN;
    std::vector<VarType> param_types;
    SourceLoc decl_loc{0, 0, 0, 0};
};

struct Node {
    enum Kind {
        N_SEQ, N_ASSIGN, N_PRINT, N_IF, N_WHILE,
        N_FUNC_DEF, N_RETURN, N_EXPR_STMT,
        N_BIN, N_UNARY, N_VAR, N_CALL, N_INT, N_FLOAT, N_BOOL
    } kind;

    std::string op;
    std::string str_val;
    long long int_val = 0;
    double float_val = 0.0;
    bool bool_val = false;
    VarType inferred_type = VarType::UNKNOWN;
    SourceLoc loc;

    Node* a = nullptr;
    Node* b = nullptr;
    Node* c = nullptr;

    std::vector<std::pair<std::string, VarType>> params;
    std::vector<std::pair<std::string, VarType>> local_symbols;
    std::vector<Node*> args;

    Node(Kind k, SourceLoc l) : kind(k), loc(l) {}
    ~Node() {
        delete a;
        delete b;
        delete c;
        for (Node* arg : args) delete arg;
    }
};

class CodeGenerator {
public:
    void generate(Node* root, const std::unordered_map<std::string, Symbol>& global_symbols, std::ostream& out);

private:
    static std::string cpp_type_str(VarType t);
    void emit_functions(Node* node, std::ostream& out);
    void emit_top_level(Node* node, std::ostream& out, int indent);
    void emit_stmt(Node* node, std::ostream& out, int indent);
    std::string emit_expr(Node* node);
};

#endif
