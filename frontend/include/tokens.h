#ifndef _LEXER_H_
#define _LEXER_H_

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>

#define MAX_VAR_NAME_LEN   64
#define MAX_VARS           64
#define INIT_TOKENS_CAP    64

enum token_type_t {
    TOK_NUM,
    TOK_VAR,
    TOK_OP,
    TOK_EOF,
    TOK_FUNC_DECL
};

enum op_t {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_POW,
    OP_ASSIGN,
    OP_LPAREN,
    OP_RPAREN,
    OP_SEMI,
    OP_LBRACE,
    OP_RBRACE,
    OP_EOF,
    OP_IF,
    OP_ELSE,
    OP_WHILE,
    OP_COMMA,
    OP_RETURN,
    OP_MAIN,
    OP_ENDMAIN,
    OP_PRINT,
    OP_LT, // <
    OP_GT, // >
    OP_LE, // <=
    OP_GE, // >=
    OP_EQ, // ==
    OP_NE, // !=
    OP_KIRDIK,
    OP_HVAT
};

struct variable_t {
    char   name[MAX_VAR_NAME_LEN];
    double value;
    int    scope;
};

struct token_t {
    token_type_t type;
    union {
        double num;
        int    var_index;
        op_t   op;
    } value;
    int start;
};

struct token_stream_t {
    token_t* data;
    size_t   size;
    size_t   capacity;
    size_t   pos;

    variable_t vars[MAX_VARS];
    size_t     var_count;

    int current_function;
    int scope_counter;
    int body_depth;       // положение. -1 - не в функции, 0 - на уровне параметров, > 0 - в самой функции
};

struct keyword_entry_t {
    const char* name;
    op_t operation;
};

const keyword_entry_t keywords[] = {
    {"else",   OP_ELSE},
    {"plusminus", OP_ASSIGN},
    {"navoz",  OP_LBRACE},
    {"zavoz",  OP_RBRACE},
    {"otvali", OP_RETURN},
    {"main",   OP_MAIN},
    {"craft",  OP_ENDMAIN},
    {"slay",   OP_PRINT},
    {"kirdik", OP_KIRDIK},
    {"hvat",   OP_HVAT},

    {"nedosol", OP_LT},
    {"peresol", OP_GT},
    {"nedosol_ladno", OP_LE},
    {"peresol_ladno", OP_GE},
    {"v_samiy_raz",   OP_EQ},
    {"ne_v_tot_posol", OP_NE}
};

const int N_KEYWORDS = sizeof (keywords) / sizeof (keywords[0]);

char* read_whole_file (const char* path);

void token_stream_init (token_stream_t* stream);
void token_stream_push (token_stream_t* stream, token_t tok);
void token_stream_free (token_stream_t* stream);

int variable_get_scope (const token_stream_t* stream, int var_index);
int find_in_scope    (token_stream_t* s, int scope, const char* name);
int declare_in_scope (token_stream_t* s, int scope, const char* name);
void lexer_error     (const char* source, int position);

token_t make_number    (double val, int position);
token_t make_variable  (int var_idx, int position);
token_t make_operation (op_t op, int position);
token_t make_eof       (int position);

void skip_whitespace  (const char* source, int* position);
token_t read_number   (const char* source, int* position);
token_t read_variable (const char* source, int* position, token_stream_t* stream);
token_t read_symbol   (const char* source, int* position);

void        tokenize           (const char* source, token_stream_t* stream);
const char* op_name            (op_t op);
void        token_stream_dump  (const token_stream_t* stream, FILE* out);
int      comment_marker_length (const char* source, int pos);

#endif
