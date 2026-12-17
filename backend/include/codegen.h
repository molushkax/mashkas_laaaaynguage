#ifndef _CODEGEN_H_
#define _CODEGEN_H_

#include "asm_writer.h"

void emit_expression (codegen_context_t* context, const ast_node_t* node);
void emit_if_statement (codegen_context_t* context, const ast_node_t* node);
void emit_while_statement (codegen_context_t* context, const ast_node_t* node);
void emit_block_statement (codegen_context_t* context, const ast_node_t* node);
void emit_assignment (codegen_context_t* context, const ast_node_t* node);
void emit_print_statement (codegen_context_t* context, const ast_node_t* node);
void emit_kirdik_statement (codegen_context_t* context, const ast_node_t* node);
void emit_return_statement (codegen_context_t* context, const ast_node_t* node);
void collect_local_vars (const ast_node_t* node, const token_stream_t* stream, int* result, int* count, int max_count);
void emit_function_declaration (codegen_context_t* context, const ast_node_t* node);
void emit_expression_statement (codegen_context_t* context, const ast_node_t* node);
void emit_statement (codegen_context_t* context, const ast_node_t* node);
void emit_main_block (codegen_context_t* context, const ast_node_t* node);
int generate_program (const ast_node_t* program_root, const token_stream_t* token_stream,
                      const char* output_path);
bool equal_double (double a, double b);

#endif
