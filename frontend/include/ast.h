#ifndef _AST_H_
#define _AST_H_

#include "tokens.h"

enum ast_node_type_t {
    AST_PROGRAM,
    AST_IF,
    AST_WHILE,
    AST_BLOCK,
    AST_ASSIGN,
    AST_NUM,
    AST_VAR,
    AST_OP,
    AST_EXPR_STATEMENT,
    AST_FUNCTION,
    AST_PARAM,
    AST_CALL,
    AST_RETURN,
    AST_MAIN,
    AST_PRINT,
    AST_KIRDIK,
    AST_HVAT
};

struct ast_node_t {
    ast_node_type_t type;
    union {
        double num;
        int    var_index;
        op_t   op;
    } value;
    struct ast_node_t* first_child;
    struct ast_node_t* next_sibling;
};

ast_node_t* ast_make_node (ast_node_type_t type);
ast_node_t* ast_make_num  (double val);
ast_node_t* ast_make_var  (int var_idx);
ast_node_t* ast_make_op   (op_t op);
ast_node_t* ast_make_binary_operation (op_t op, ast_node_t* left, ast_node_t* right);
ast_node_t* ast_make_assignment (ast_node_t* var_node, ast_node_t* expr_node);
ast_node_t* ast_get_child       (const ast_node_t* node, size_t index);
size_t      ast_count_children  (const ast_node_t* node);
void ast_add_child        (ast_node_t* parent, ast_node_t* child);

void        ast_free      (ast_node_t* node);
double      ast_eval      (const ast_node_t* node, token_stream_t* stream);
void      ast_dump_node   (const ast_node_t* node, const token_stream_t* stream,
                           FILE* out, size_t* id);
void       ast_dump_dot   (const ast_node_t* node, const token_stream_t* stream, const char* filename);

#endif
