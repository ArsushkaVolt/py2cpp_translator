#include "diag.hpp"
#include <iostream>
#include <fstream>
#include <cstdlib>

static std::string current_file;
static std::vector<std::string> source_lines;
static int error_count = 0;

void diag_init(const std::string& filename) {
    current_file = filename;
    source_lines.clear();
    error_count = 0;
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        source_lines.push_back(line);
    }
}

static void show_source_line(SourceLoc loc) {
    if (loc.first_line <= 0 || loc.first_line > (int)source_lines.size()) return;
    const std::string& line = source_lines[loc.first_line - 1];
    std::cerr << "  " << loc.first_line << " | " << line << "\n";
    std::cerr << "    | ";
    int col = (loc.first_column > 0) ? loc.first_column : 1;
    for (int i = 1; i < col; ++i) {
        std::cerr << (i <= (int)line.size() && line[i - 1] == '\t' ? '\t' : ' ');
    }
    std::cerr << "^";
    int len = loc.last_column - loc.first_column;
    for (int i = 1; i < len; ++i) std::cerr << "~";
    std::cerr << "\n";
}

void error_at(SourceLoc loc, const std::string& msg) {
    std::cerr << current_file << ":" << loc.first_line << ":" << loc.first_column
              << ": ошибка: " << msg << "\n";
    show_source_line(loc);
    if (++error_count >= 20) {
        std::cerr << "Слишком много ошибок (более 20). Трансляция прервана.\n";
        std::exit(1);
    }
}

int get_error_count() {
    return error_count;
}
