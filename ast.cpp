#include "ast.hpp"

std::string CodeGenerator::cpp_type_str(VarType t) {
    switch (t) {
        case VarType::INT:   return "int";
        case VarType::FLOAT: return "double";
        case VarType::BOOL:  return "bool";
        case VarType::VOID:  return "void";
        default:             return "int";
    }
}

std::string CodeGenerator::emit_expr(Node* node) {
    if (!node) return "";
    switch (node->kind) {
        case Node::N_INT:   return std::to_string(node->int_val);
        case Node::N_FLOAT: return std::to_string(node->float_val);
        case Node::N_BOOL:  return node->bool_val ? "true" : "false";
        case Node::N_VAR:   return node->str_val;
        case Node::N_UNARY:
            return "(" + node->op + emit_expr(node->a) + ")";
        case Node::N_BIN:
            if (node->op == "/") {
                return "(static_cast<double>(" + emit_expr(node->a) + ") / " + emit_expr(node->b) + ")";
            }
            return "(" + emit_expr(node->a) + " " + node->op + " " + emit_expr(node->b) + ")";
        case Node::N_CALL: {
            std::string res = node->str_val + "(";
            for (size_t i = 0; i < node->args.size(); ++i) {
                if (i > 0) res += ", ";
                res += emit_expr(node->args[i]);
            }
            res += ")";
            return res;
        }
        default:
            return "";
    }
}

void CodeGenerator::emit_stmt(Node* node, std::ostream& out, int indent) {
    if (!node) return;
    std::string pad(indent * 4, ' ');
    switch (node->kind) {
        case Node::N_SEQ:
            emit_stmt(node->a, out, indent);
            emit_stmt(node->b, out, indent);
            break;
        case Node::N_ASSIGN:
            out << pad << node->str_val << " = " << emit_expr(node->a) << ";\n";
            break;
        case Node::N_PRINT:
            out << pad << "std::cout << " << emit_expr(node->a) << " << std::endl;\n";
            break;
        case Node::N_IF:
            out << pad << "if (" << emit_expr(node->a) << ") {\n";
            emit_stmt(node->b, out, indent + 1);
            out << pad << "}";
            if (node->c) {
                out << " else {\n";
                emit_stmt(node->c, out, indent + 1);
                out << pad << "}";
            }
            out << "\n";
            break;
        case Node::N_WHILE:
            out << pad << "while (" << emit_expr(node->a) << ") {\n";
            emit_stmt(node->b, out, indent + 1);
            out << pad << "}\n";
            break;
        case Node::N_RETURN:
            if (node->a) {
                out << pad << "return " << emit_expr(node->a) << ";\n";
            } else {
                out << pad << "return;\n";
            }
            break;
        case Node::N_EXPR_STMT:
            out << pad << emit_expr(node->a) << ";\n";
            break;
        case Node::N_FUNC_DEF:
        default:
            break;
    }
}

void CodeGenerator::emit_functions(Node* node, std::ostream& out) {
    if (!node) return;
    if (node->kind == Node::N_SEQ) {
        emit_functions(node->a, out);
        emit_functions(node->b, out);
        return;
    }
    if (node->kind == Node::N_FUNC_DEF) {
        out << cpp_type_str(node->inferred_type) << " " << node->str_val << "(";
        for (size_t i = 0; i < node->params.size(); ++i) {
            if (i > 0) out << ", ";
            out << cpp_type_str(node->params[i].second) << " " << node->params[i].first;
        }
        out << ") {\n";
        for (const auto& loc_var : node->local_symbols) {
            out << "    " << cpp_type_str(loc_var.second) << " " << loc_var.first << " = 0;\n";
        }
        if (!node->local_symbols.empty()) out << "\n";
        emit_stmt(node->a, out, 1);
        out << "}\n\n";
    }
}

void CodeGenerator::emit_top_level(Node* node, std::ostream& out, int indent) {
    if (!node) return;
    if (node->kind == Node::N_SEQ) {
        emit_top_level(node->a, out, indent);
        emit_top_level(node->b, out, indent);
        return;
    }
    if (node->kind != Node::N_FUNC_DEF) {
        emit_stmt(node, out, indent);
    }
}

void CodeGenerator::generate(Node* root, const std::unordered_map<std::string, Symbol>& global_symbols, std::ostream& out) {
    out << "// Сгенерировано транслятором Python -> C++\n";
    out << "#include <iostream>\n";
    out << "#include <cmath>\n\n";

    bool has_globals = false;
    for (const auto& kv : global_symbols) {
        if (!kv.second.is_func) {
            out << cpp_type_str(kv.second.type) << " " << kv.first << " = 0;\n";
            has_globals = true;
        }
    }
    if (has_globals) out << "\n";

    emit_functions(root, out);

    out << "int main() {\n";
    out << "    std::cout << std::boolalpha;\n";
    emit_top_level(root, out, 1);
    out << "    return 0;\n";
    out << "}\n";
}
