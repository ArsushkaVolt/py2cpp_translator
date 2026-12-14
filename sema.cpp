#include "sema.hpp"
#include <algorithm>

std::string SemanticAnalyzer::type_to_str(VarType t) {
    switch (t) {
        case VarType::INT:     return "int";
        case VarType::FLOAT:   return "float";
        case VarType::BOOL:    return "bool";
        case VarType::VOID:    return "void";
        default:               return "unknown";
    }
}

bool SemanticAnalyzer::is_numeric(VarType t) {
    return t == VarType::INT || t == VarType::FLOAT;
}

VarType SemanticAnalyzer::unify_numeric(VarType a, VarType b) {
    if (a == VarType::FLOAT || b == VarType::FLOAT) return VarType::FLOAT;
    return VarType::INT;
}

void SemanticAnalyzer::enter_scope() {
    current_scope = new Scope(current_scope);
}

void SemanticAnalyzer::exit_scope() {
    Scope* old = current_scope;
    current_scope = current_scope->parent;
    delete old;
}

bool SemanticAnalyzer::analyze(Node* root) {
    global_scope.symbols.clear();
    current_scope = &global_scope;
    current_function = nullptr;

    if (!root) return true;
    check_stmt(root);

    return get_error_count() == 0;
}

void SemanticAnalyzer::check_stmt(Node* node) {
    if (!node) return;

    switch (node->kind) {
        case Node::N_SEQ:
            check_stmt(node->a);
            check_stmt(node->b);
            break;

        case Node::N_ASSIGN: {
            VarType rhs_type = check_expr(node->a);
            if (rhs_type == VarType::VOID) {
                error_at(node->loc, "семантическая ошибка: нельзя присвоить результат функции, не возвращающей значение");
                rhs_type = VarType::INT;
            }
            if (rhs_type == VarType::UNKNOWN) {
                rhs_type = VarType::INT;
            }

            Symbol* existing = current_scope->lookup_local(node->str_val);
            if (!existing) {
                Symbol sym;
                sym.name = node->str_val;
                sym.is_func = false;
                sym.type = rhs_type;
                sym.decl_loc = node->loc;
                current_scope->symbols[node->str_val] = sym;
                node->inferred_type = rhs_type;
            } else {
                if (existing->is_func) {
                    error_at(node->loc, "семантическая ошибка: идентификатор '" + node->str_val + "' является функцией, присваивание невозможно");
                    break;
                }
                if (existing->type == VarType::INT && rhs_type == VarType::FLOAT) {
                    existing->type = VarType::FLOAT;
                } else if (existing->type != rhs_type && !(existing->type == VarType::FLOAT && rhs_type == VarType::INT)) {
                    error_at(node->loc, "семантическая ошибка: несовместимые типы при присваивании переменной '" +
                             node->str_val + "' (ожидался " + type_to_str(existing->type) +
                             ", получен " + type_to_str(rhs_type) + ")");
                }
                node->inferred_type = existing->type;
            }
            break;
        }

        case Node::N_PRINT: {
            VarType t = check_expr(node->a);
            if (t == VarType::VOID) {
                error_at(node->a->loc, "семантическая ошибка: выражение в print() не возвращает значения");
            }
            break;
        }

        case Node::N_IF: {
            VarType cond_type = check_expr(node->a);
            if (cond_type == VarType::VOID) {
                error_at(node->a->loc, "семантическая ошибка: условие оператора 'if' должно иметь значение");
            }
            check_stmt(node->b);
            check_stmt(node->c);
            break;
        }

        case Node::N_WHILE: {
            VarType cond_type = check_expr(node->a);
            if (cond_type == VarType::VOID) {
                error_at(node->a->loc, "семантическая ошибка: условие цикла 'while' должно иметь значение");
            }
            check_stmt(node->b);
            break;
        }

        case Node::N_FUNC_DEF: {
            if (current_function != nullptr) {
                error_at(node->loc, "семантическая ошибка: вложенное объявление функции '" + node->str_val + "' не поддерживается");
                return;
            }
            if (global_scope.lookup_local(node->str_val)) {
                error_at(node->loc, "семантическая ошибка: повторное объявление функции '" + node->str_val + "'");
                return;
            }

            Symbol func_sym;
            func_sym.name = node->str_val;
            func_sym.is_func = true;
            func_sym.type = VarType::VOID;
            func_sym.decl_loc = node->loc;
            for (const auto& p : node->params) {
                func_sym.param_types.push_back(p.second);
            }
            global_scope.symbols[node->str_val] = func_sym;

            Symbol* saved_func = current_function;
            current_function = &global_scope.symbols[node->str_val];
            enter_scope();

            for (const auto& p : node->params) {
                if (current_scope->lookup_local(p.first)) {
                    error_at(node->loc, "семантическая ошибка: дублирующееся имя параметра '" + p.first + "'");
                }
                Symbol param_sym;
                param_sym.name = p.first;
                param_sym.is_func = false;
                param_sym.type = p.second;
                param_sym.decl_loc = node->loc;
                current_scope->symbols[p.first] = param_sym;
            }

            check_stmt(node->a);

            node->local_symbols.clear();
            for (const auto& kv : current_scope->symbols) {
                bool is_param = false;
                for (const auto& p : node->params) {
                    if (p.first == kv.first) { is_param = true; break; }
                }
                if (!is_param) {
                    node->local_symbols.push_back({kv.first, kv.second.type});
                }
            }
            node->inferred_type = current_function->type;

            exit_scope();
            current_function = saved_func;
            break;
        }

        case Node::N_RETURN: {
            if (!current_function) {
                error_at(node->loc, "семантическая ошибка: оператор 'return' вне тела функции");
                break;
            }
            VarType ret_type = node->a ? check_expr(node->a) : VarType::VOID;
            if (current_function->type == VarType::VOID) {
                current_function->type = ret_type;
            } else if (current_function->type != ret_type) {
                if (is_numeric(current_function->type) && is_numeric(ret_type)) {
                    current_function->type = unify_numeric(current_function->type, ret_type);
                } else {
                    error_at(node->loc, "семантическая ошибка: несогласованный тип возврата в функции '" +
                             current_function->name + "' (ожидался " + type_to_str(current_function->type) +
                             ", получен " + type_to_str(ret_type) + ")");
                }
            }
            node->inferred_type = ret_type;
            break;
        }

        case Node::N_EXPR_STMT:
            check_expr(node->a);
            break;

        default:
            break;
    }
}

VarType SemanticAnalyzer::check_expr(Node* node) {
    if (!node) return VarType::UNKNOWN;

    switch (node->kind) {
        case Node::N_INT:
            return node->inferred_type = VarType::INT;

        case Node::N_FLOAT:
            return node->inferred_type = VarType::FLOAT;

        case Node::N_BOOL:
            return node->inferred_type = VarType::BOOL;

        case Node::N_VAR: {
            Symbol* sym = current_scope->lookup(node->str_val);
            if (!sym) {
                error_at(node->loc, "семантическая ошибка: использование необъявленной переменной '" + node->str_val + "'");
                Symbol dummy{node->str_val, false, VarType::INT, {}, node->loc};
                current_scope->symbols[node->str_val] = dummy;
                return node->inferred_type = VarType::INT;
            }
            if (sym->is_func) {
                error_at(node->loc, "семантическая ошибка: функция '" + node->str_val + "' использована без вызова '()'");
                return node->inferred_type = VarType::UNKNOWN;
            }
            return node->inferred_type = sym->type;
        }

        case Node::N_CALL: {
            Symbol* sym = global_scope.lookup_local(node->str_val);
            if (!sym || !sym->is_func) {
                error_at(node->loc, "семантическая ошибка: вызов неопределённой функции '" + node->str_val + "'");
                for (Node* arg : node->args) check_expr(arg);
                return node->inferred_type = VarType::UNKNOWN;
            }
            if (node->args.size() != sym->param_types.size()) {
                error_at(node->loc, "семантическая ошибка: функция '" + node->str_val + "' ожидает аргументов: " +
                         std::to_string(sym->param_types.size()) + ", передано: " + std::to_string(node->args.size()));
            }
            size_t count = std::min(node->args.size(), sym->param_types.size());
            for (size_t i = 0; i < count; ++i) {
                VarType arg_t = check_expr(node->args[i]);
                VarType exp_t = sym->param_types[i];
                if (arg_t != VarType::UNKNOWN && arg_t != exp_t && !(exp_t == VarType::FLOAT && arg_t == VarType::INT)) {
                    error_at(node->args[i]->loc, "семантическая ошибка: неверный тип аргумента " + std::to_string(i + 1) +
                             " при вызове '" + node->str_val + "' (ожидался " + type_to_str(exp_t) +
                             ", получен " + type_to_str(arg_t) + ")");
                }
            }
            return node->inferred_type = sym->type;
        }

        case Node::N_UNARY: {
            VarType t = check_expr(node->a);
            if (t == VarType::UNKNOWN) return node->inferred_type = VarType::UNKNOWN;

            if (node->op == "!") {
                return node->inferred_type = VarType::BOOL;
            }
            if (node->op == "-") {
                if (!is_numeric(t)) {
                    error_at(node->loc, "семантическая ошибка: унарный '-' неприменим к типу '" + type_to_str(t) + "'");
                    return node->inferred_type = VarType::INT;
                }
                return node->inferred_type = t;
            }
            return node->inferred_type = t;
        }

        case Node::N_BIN: {
            VarType t1 = check_expr(node->a);
            VarType t2 = check_expr(node->b);
            if (t1 == VarType::UNKNOWN || t2 == VarType::UNKNOWN) {
                return node->inferred_type = VarType::UNKNOWN;
            }

            if (node->op == "&&" || node->op == "||") {
                return node->inferred_type = VarType::BOOL;
            }

            if (node->op == "==" || node->op == "!=" ||
                node->op == "<"  || node->op == ">"  ||
                node->op == "<=" || node->op == ">=") {
                if ((is_numeric(t1) && is_numeric(t2)) || (t1 == VarType::BOOL && t2 == VarType::BOOL)) {
                    return node->inferred_type = VarType::BOOL;
                }
                error_at(node->loc, "семантическая ошибка: нельзя сравнивать типы '" +
                         type_to_str(t1) + "' и '" + type_to_str(t2) + "'");
                return node->inferred_type = VarType::BOOL;
            }

            if (!is_numeric(t1) || !is_numeric(t2)) {
                error_at(node->loc, "семантическая ошибка: арифметическая операция '" + node->op +
                         "' требует числовые операнды (получены '" + type_to_str(t1) + "' и '" + type_to_str(t2) + "')");
                return node->inferred_type = VarType::INT;
            }

            if (node->op == "/" || node->op == "%") {
                bool is_zero = (node->b->kind == Node::N_INT && node->b->int_val == 0) ||
                               (node->b->kind == Node::N_FLOAT && node->b->float_val == 0.0);
                if (is_zero) {
                    error_at(node->b->loc, "семантическая ошибка: деление на ноль");
                }
            }

            if (node->op == "%") {
                if (t1 != VarType::INT || t2 != VarType::INT) {
                    error_at(node->loc, "семантическая ошибка: оператор '%' применим только к целым числам (int)");
                }
                return node->inferred_type = VarType::INT;
            }

            if (node->op == "/") {
                return node->inferred_type = VarType::FLOAT;
            }

            return node->inferred_type = unify_numeric(t1, t2);
        }

        default:
            return VarType::UNKNOWN;
    }
}
