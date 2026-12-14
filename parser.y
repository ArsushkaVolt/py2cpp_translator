%locations
%define parse.error verbose

%code requires {
#include <vector>
#include <string>
#include <utility>
#include "ast.hpp"
#include "diag.hpp"
}

%code {
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern int yylex();
void yyerror(const char* s);

Node* ast_root = nullptr;

static SourceLoc to_loc(const YYLTYPE& l) {
    return {l.first_line, l.first_column, l.last_line, l.last_column};
}

static Node* make_bin(const std::string& op, Node* a, Node* b, const YYLTYPE& loc) {
    Node* n = new Node(Node::N_BIN, to_loc(loc));
    n->op = op; n->a = a; n->b = b;
    return n;
}
}

%union {
    long long ival;
    double fval;
    char* sval;
    VarType vtype;
    Node* node;
    std::vector<std::pair<std::string, VarType>>* param_list;
    std::vector<Node*>* arg_list;
}

%token <sval> ID "идентификатор"
%token <ival> INT_NUM "целое число"
%token <fval> FLOAT_NUM "вещественное число"

%token DEF "def"
%token RETURN "return"
%token IF "if"
%token ELSE "else"
%token WHILE "while"
%token PRINT "print"
%token AND "and"
%token OR "or"
%token NOT "not"
%token TRUE "True"
%token FALSE "False"
%token TYPE_INT "int"
%token TYPE_FLOAT "float"
%token TYPE_BOOL "bool"

%token NEWLINE "перевод строки"
%token INDENT "отступ"
%token DEDENT "уменьшение отступа"
%token BAD "ошибочный токен"

%token ASSIGN "="
%token EQ "=="
%token NE "!="
%token LT "<"
%token GT ">"
%token LE "<="
%token GE ">="
%token PLUS "+"
%token MINUS "-"
%token MUL "*"
%token DIV "/"
%token MOD "%"
%token COLON ":"
%token COMMA ","
%token LPAREN "("
%token RPAREN ")"

%type <node> program stmt_list stmt simple_stmt compound_stmt suite
%type <node> expr logic_or logic_and logic_not comparison arith_expr term factor atom
%type <vtype> type_name
%type <param_list> param_list opt_params
%type <arg_list> arg_list opt_args

%destructor { free($$); } ID
%destructor { delete $$; } stmt_list stmt simple_stmt compound_stmt suite expr logic_or logic_and logic_not comparison arith_expr term factor atom
%destructor { delete $$; } param_list opt_params
%destructor { if ($$) { for (Node* n : *$$) delete n; delete $$; } } arg_list opt_args

%%

program
    : /* пусто */       { ast_root = nullptr; }
    | stmt_list         { ast_root = $1; }
    ;

stmt_list
    : stmt              { $$ = $1; }
    | stmt_list stmt    {
        if (!$1) $$ = $2;
        else if (!$2) $$ = $1;
        else {
            $$ = new Node(Node::N_SEQ, to_loc(@$));
            $$->a = $1; $$->b = $2;
        }
    }
    ;

stmt
    : simple_stmt NEWLINE   { $$ = $1; }
    | compound_stmt         { $$ = $1; }
    | NEWLINE               { $$ = nullptr; }
    | error NEWLINE         { yyerrok; $$ = nullptr; }
    ;

simple_stmt
    : ID ASSIGN expr {
        $$ = new Node(Node::N_ASSIGN, to_loc(@$));
        $$->str_val = $1;
        $$->a = $3;
        free($1);
    }
    | PRINT LPAREN expr RPAREN {
        $$ = new Node(Node::N_PRINT, to_loc(@$));
        $$->a = $3;
    }
    | RETURN expr {
        $$ = new Node(Node::N_RETURN, to_loc(@$));
        $$->a = $2;
    }
    | RETURN {
        $$ = new Node(Node::N_RETURN, to_loc(@$));
    }
    | ID LPAREN opt_args RPAREN {
        Node* call = new Node(Node::N_CALL, to_loc(@$));
        call->str_val = $1;
        if ($3) { call->args = *$3; delete $3; }
        free($1);
        $$ = new Node(Node::N_EXPR_STMT, to_loc(@$));
        $$->a = call;
    }
    ;

type_name
    : TYPE_INT   { $$ = VarType::INT; }
    | TYPE_FLOAT { $$ = VarType::FLOAT; }
    | TYPE_BOOL  { $$ = VarType::BOOL; }
    ;

opt_params
    : /* пусто */ { $$ = new std::vector<std::pair<std::string, VarType>>(); }
    | param_list  { $$ = $1; }
    ;

param_list
    : ID COLON type_name {
        $$ = new std::vector<std::pair<std::string, VarType>>();
        $$->push_back({$1, $3});
        free($1);
    }
    | param_list COMMA ID COLON type_name {
        $$ = $1;
        $$->push_back({$3, $5});
        free($3);
    }
    ;

compound_stmt
    : DEF ID LPAREN opt_params RPAREN COLON suite {
        $$ = new Node(Node::N_FUNC_DEF, to_loc(@$));
        $$->str_val = $2;
        if ($4) { $$->params = *$4; delete $4; }
        $$->a = $7;
        free($2);
    }
    | IF expr COLON suite {
        $$ = new Node(Node::N_IF, to_loc(@$));
        $$->a = $2; $$->b = $4;
    }
    | IF expr COLON suite ELSE COLON suite {
        $$ = new Node(Node::N_IF, to_loc(@$));
        $$->a = $2; $$->b = $4; $$->c = $7;
    }
    | WHILE expr COLON suite {
        $$ = new Node(Node::N_WHILE, to_loc(@$));
        $$->a = $2; $$->b = $4;
    }
    ;

suite
    : NEWLINE INDENT stmt_list DEDENT { $$ = $3; }
    ;

expr
    : logic_or { $$ = $1; }
    ;

logic_or
    : logic_or OR logic_and { $$ = make_bin("||", $1, $3, @2); }
    | logic_and             { $$ = $1; }
    ;

logic_and
    : logic_and AND logic_not { $$ = make_bin("&&", $1, $3, @2); }
    | logic_not               { $$ = $1; }
    ;

logic_not
    : NOT logic_not {
        $$ = new Node(Node::N_UNARY, to_loc(@1));
        $$->op = "!"; $$->a = $2;
    }
    | comparison { $$ = $1; }
    ;

comparison
    : arith_expr EQ arith_expr { $$ = make_bin("==", $1, $3, @2); }
    | arith_expr NE arith_expr { $$ = make_bin("!=", $1, $3, @2); }
    | arith_expr LT arith_expr { $$ = make_bin("<",  $1, $3, @2); }
    | arith_expr GT arith_expr { $$ = make_bin(">",  $1, $3, @2); }
    | arith_expr LE arith_expr { $$ = make_bin("<=", $1, $3, @2); }
    | arith_expr GE arith_expr { $$ = make_bin(">=", $1, $3, @2); }
    | arith_expr               { $$ = $1; }
    ;

arith_expr
    : arith_expr PLUS term  { $$ = make_bin("+", $1, $3, @2); }
    | arith_expr MINUS term { $$ = make_bin("-", $1, $3, @2); }
    | term                  { $$ = $1; }
    ;

term
    : term MUL factor { $$ = make_bin("*", $1, $3, @2); }
    | term DIV factor { $$ = make_bin("/", $1, $3, @2); }
    | term MOD factor { $$ = make_bin("%", $1, $3, @2); }
    | factor          { $$ = $1; }
    ;

factor
    : MINUS factor {
        $$ = new Node(Node::N_UNARY, to_loc(@1));
        $$->op = "-"; $$->a = $2;
    }
    | PLUS factor  { $$ = $2; }
    | atom         { $$ = $1; }
    ;

opt_args
    : /* пусто */ { $$ = new std::vector<Node*>(); }
    | arg_list    { $$ = $1; }
    ;

arg_list
    : expr {
        $$ = new std::vector<Node*>();
        $$->push_back($1);
    }
    | arg_list COMMA expr {
        $$ = $1;
        $$->push_back($3);
    }
    ;

atom
    : ID {
        $$ = new Node(Node::N_VAR, to_loc(@1));
        $$->str_val = $1;
        free($1);
    }
    | ID LPAREN opt_args RPAREN {
        $$ = new Node(Node::N_CALL, to_loc(@$));
        $$->str_val = $1;
        if ($3) { $$->args = *$3; delete $3; }
        free($1);
    }
    | INT_NUM {
        $$ = new Node(Node::N_INT, to_loc(@1));
        $$->int_val = $1;
    }
    | FLOAT_NUM {
        $$ = new Node(Node::N_FLOAT, to_loc(@1));
        $$->float_val = $1;
    }
    | TRUE {
        $$ = new Node(Node::N_BOOL, to_loc(@1));
        $$->bool_val = true;
    }
    | FALSE {
        $$ = new Node(Node::N_BOOL, to_loc(@1));
        $$->bool_val = false;
    }
    | LPAREN expr RPAREN { $$ = $2; }
    ;

%%

void yyerror(const char* s) {
    if (yychar == BAD) return;
    error_at(to_loc(yylloc), s);
}
