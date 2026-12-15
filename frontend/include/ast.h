#ifndef _AST_H_
#define _AST_H_

#include "tokens.h"

enum ast_node_type_t {
    AST_NUM,
    AST_VAR,
    AST_OP
};

struct ast_node_t {
    ast_node_type_t type;
    union {
        double num;
        int    var_idx;
        op_t   op;
    } value;
    struct ast_node_t* left;
    struct ast_node_t* right;
};

ast_node_t* ast_make_num  (double val);
ast_node_t* ast_make_var  (int var_idx);
ast_node_t* ast_make_op   (op_t op, ast_node_t* left, ast_node_t* right);
void        ast_free      (ast_node_t* node);

double      ast_eval      (const ast_node_t* node, token_stream_t* stream);
void ast_dump_node        (const ast_node_t* node, const token_stream_t* stream,
                           FILE* out, size_t* id);
void        ast_dump_dot  (const ast_node_t* node, const token_stream_t* stream, const char* filename);

#endif
