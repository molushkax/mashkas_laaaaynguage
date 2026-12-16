#ifndef _PARSER_H_
#define _PARSER_H_

#include "ast.h"

token_t peek      (const token_stream_t* stream);
token_t consume   (token_stream_t* stream);
void parser_error (const token_stream_t* stream);
int is_op         (token_t tok, op_t op);
void expect_op    (token_stream_t* stream, op_t op);

ast_node_t* parse_program      (token_stream_t* stream);
ast_node_t* parse_main_program   (token_stream_t* stream);
ast_node_t* parse_statement    (token_stream_t* stream);
ast_node_t* parse_if_statement (token_stream_t* stream);
ast_node_t* parse_while_statement (token_stream_t* stream);
ast_node_t* parse_function_declaration (token_stream_t* stream);
ast_node_t* parse_return_statement (token_stream_t* stream);
ast_node_t* parse_print_statement (token_stream_t* stream);
ast_node_t* parse_kirdik_statement (token_stream_t* stream);
ast_node_t* parse_block        (token_stream_t* stream);
ast_node_t* parse_assignment_statement (token_stream_t* stream);
ast_node_t* parse_comparison (token_stream_t* stream);
ast_node_t* parse_additive   (token_stream_t* stream);
ast_node_t* parse_expression_statement (token_stream_t* stream);
ast_node_t* parse_expression (token_stream_t* stream);
ast_node_t* parse_term       (token_stream_t* stream);
ast_node_t* parse_unary      (token_stream_t* stream);
ast_node_t* parse_power      (token_stream_t* stream);
ast_node_t* parse_atom       (token_stream_t* stream);

#endif
