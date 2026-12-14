#include <iostream>
#include <fstream>
#include <cstdio>
#include "ast.hpp"
#include "sema.hpp"
#include "diag.hpp"

extern FILE* yyin;
extern int yyparse();
extern Node* ast_root;

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Использование: " << argv[0] << " <входной_файл.py> [выходной_файл.cpp]\n";
        return 1;
    }

    std::string in_file = argv[1];
    std::string out_file = (argc >= 3) ? argv[2] : "output.cpp";

    yyin = std::fopen(in_file.c_str(), "r");
    if (!yyin) {
        std::cerr << "Не удалось открыть входной файл: " << in_file << "\n";
        return 1;
    }

    diag_init(in_file);

    yyparse();
    std::fclose(yyin);

    if (get_error_count() > 0) {
        std::cerr << "Обнаружено синтаксических/лексических ошибок: " << get_error_count() << ". Генерация кода отменена.\n";
        delete ast_root;
        return 1;
    }

    SemanticAnalyzer sema;
    if (!sema.analyze(ast_root)) {
        std::cerr << "Обнаружено семантических ошибок: " << get_error_count() << ". Генерация кода отменена.\n";
        delete ast_root;
        return 1;
    }

    std::ofstream out(out_file);
    if (!out) {
        std::cerr << "Не удалось создать выходной файл: " << out_file << "\n";
        delete ast_root;
        return 1;
    }

    CodeGenerator gen;
    gen.generate(ast_root, sema.get_global_symbols(), out);
    delete ast_root;

    std::cout << "Трансляция успешно завершена -> " << out_file << "\n";
    return 0;
}
