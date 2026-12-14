#ifndef DIAG_HPP
#define DIAG_HPP

#include <string>
#include <vector>

struct SourceLoc {
    int first_line;
    int first_column;
    int last_line;
    int last_column;
};

void diag_init(const std::string& filename);
void error_at(SourceLoc loc, const std::string& msg);
int get_error_count();

#endif
