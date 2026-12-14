%option noyywrap nounput nodefault yylineno

%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "ast.hpp"
#include "parser.tab.hpp"
#include "diag.hpp"

static int col = 1;
static std::vector<int> indent_stack = {0};
static int pending_dedents = 0;
static bool at_line_start = true;

#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno; \
    yylloc.first_column = col; \
    col += yyleng; \
    yylloc.last_column = col;

static SourceLoc scan_loc() {
    return {yylloc.first_line, yylloc.first_column, yylloc.last_line, yylloc.last_column};
}
%}

%x LINE_BODY

%%

%{
    if (pending_dedents > 0) {
        pending_dedents--;
        return DEDENT;
    }
%}

<INITIAL>[ \t]*#.*\r?\n     { col = 1; }
<INITIAL>[ \t]*\r?\n        { col = 1; }

<INITIAL>[ \t]+ {
    int indent = 0;
    for (int i = 0; i < yyleng; ++i) {
        indent += (yytext[i] == '\t') ? 4 : 1;
    }
    BEGIN(LINE_BODY);
    if (indent > indent_stack.back()) {
        indent_stack.push_back(indent);
        return INDENT;
    } else if (indent < indent_stack.back()) {
        while (indent_stack.size() > 1 && indent < indent_stack.back()) {
            indent_stack.pop_back();
            pending_dedents++;
        }
        if (indent != indent_stack.back()) {
            error_at(scan_loc(), "некорректный уровень отступа (IndentationError)");
        }
        if (pending_dedents > 0) {
            pending_dedents--;
            return DEDENT;
        }
    }
}

<INITIAL>[^ \t\r\n#] {
    yyless(0);
    col--;
    BEGIN(LINE_BODY);
    if (indent_stack.back() > 0) {
        while (indent_stack.size() > 1) {
            indent_stack.pop_back();
            pending_dedents++;
        }
        if (pending_dedents > 0) {
            pending_dedents--;
            return DEDENT;
        }
    }
}

<LINE_BODY>#.*          { }
<LINE_BODY>[ \t]+       { }
<LINE_BODY>\r?\n        { col = 1; at_line_start = true; BEGIN(INITIAL); return NEWLINE; }

<LINE_BODY>"def"        { return DEF; }
<LINE_BODY>"return"     { return RETURN; }
<LINE_BODY>"if"         { return IF; }
<LINE_BODY>"else"       { return ELSE; }
<LINE_BODY>"while"      { return WHILE; }
<LINE_BODY>"print"      { return PRINT; }
<LINE_BODY>"and"        { return AND; }
<LINE_BODY>"or"         { return OR; }
<LINE_BODY>"not"        { return NOT; }
<LINE_BODY>"True"       { return TRUE; }
<LINE_BODY>"False"      { return FALSE; }
<LINE_BODY>"int"        { return TYPE_INT; }
<LINE_BODY>"float"      { return TYPE_FLOAT; }
<LINE_BODY>"bool"       { return TYPE_BOOL; }

<LINE_BODY>"=="         { return EQ; }
<LINE_BODY>"!="         { return NE; }
<LINE_BODY>"<="         { return LE; }
<LINE_BODY>">="         { return GE; }
<LINE_BODY>"<"          { return LT; }
<LINE_BODY>">"          { return GT; }
<LINE_BODY>"="          { return ASSIGN; }
<LINE_BODY>"+"          { return PLUS; }
<LINE_BODY>"-"          { return MINUS; }
<LINE_BODY>"*"          { return MUL; }
<LINE_BODY>"/"          { return DIV; }
<LINE_BODY>"%"          { return MOD; }
<LINE_BODY>":"          { return COLON; }
<LINE_BODY>","          { return COMMA; }
<LINE_BODY>"("          { return LPAREN; }
<LINE_BODY>")"          { return RPAREN; }

<LINE_BODY>[0-9]+\.[0-9]+([eE][+-]?[0-9]+)? {
    yylval.fval = std::atof(yytext);
    return FLOAT_NUM;
}

<LINE_BODY>[0-9]+(\.[0-9]+){2,} {
    error_at(scan_loc(), std::string("некорректное вещественное число '") + yytext + "'");
    return BAD;
}

<LINE_BODY>[0-9]+ {
    yylval.ival = std::atoll(yytext);
    return INT_NUM;
}

<LINE_BODY>[a-zA-Z_][a-zA-Z0-9_]* {
    yylval.sval = strdup(yytext);
    return ID;
}

<INITIAL,LINE_BODY><<EOF>> {
    if (indent_stack.size() > 1) {
        indent_stack.pop_back();
        return DEDENT;
    }
    return 0;
}

<LINE_BODY>. {
    error_at(scan_loc(), std::string("недопустимый символ '") + yytext + "'");
    return BAD;
}

%%
