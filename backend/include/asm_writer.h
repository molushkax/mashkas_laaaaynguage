#ifndef _ASM_WRITER_H_
#define _ASM_WRITER_H_

#include "../../frontend/include/parser.h"
#include <stdio.h>

struct codegen_context_t {
    FILE* output_file;
    const token_stream_t* token_stream;
    int variable_ram_addresses[512];
    size_t next_label_number;
    int in_function;
    const char* current_epilogue_label;
};

void emit_label (codegen_context_t* context, const char* label_name);
void emit_command_no_args (codegen_context_t* context, const char* command_name);
void emit_command_with_number (codegen_context_t* context, const char* command_name, int number);
void emit_command_with_label (codegen_context_t* context, const char* command_name, const char* label_name);
void generate_label_name (codegen_context_t* context, char* buffer);
void emit_push_number (codegen_context_t* context, double value);
void emit_push_nonnegative_number (codegen_context_t* context, double value);
int is_comparison_operation (op_t operation);
const char* get_comparison_jump_instruction (op_t operation);
const char* get_inverse_comparison_jump (op_t operation);

#endif
