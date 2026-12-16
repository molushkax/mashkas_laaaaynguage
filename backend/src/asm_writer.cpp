#include "../include/asm_writer.h"
#include <stdio.h>
#include <math.h>

void emit_label (codegen_context_t* context, const char* label_name) {
    assert (context != NULL);
    assert (label_name != NULL);

    fprintf (context->output_file, ":%s\n", label_name);
}

void emit_command_no_args (codegen_context_t* context, const char* command_name) {
    assert (context != NULL);
    assert (command_name != NULL);

    fprintf (context->output_file, "%s\n", command_name);
}

void emit_command_with_number (codegen_context_t* context, const char* command_name, int number) {
    assert (context != NULL);
    assert (command_name != NULL);

    fprintf (context->output_file, "%s %d\n", command_name, number);
}

void emit_command_with_label (codegen_context_t* context, const char* command_name, const char* label_name) {
    assert (context != NULL);
    assert (command_name != NULL);
    assert (label_name   != NULL);

    fprintf (context->output_file, "%s :%s\n", command_name, label_name);
}

void generate_label_name (codegen_context_t* context, char* buffer) {
    assert (context != NULL);
    assert (buffer  != NULL);

    snprintf (buffer, 32, "L%zu", context->next_label_number++);
}

void emit_push_number (codegen_context_t* context, double value) {
    assert (context != NULL);

    if (value < 0) {
        emit_command_with_number     (context, "PUSH", 0);
        emit_push_nonnegative_number (context, -value);
        emit_command_no_args         (context, "SUB");
        return;
    }

    emit_push_nonnegative_number (context, value);
}

void emit_push_nonnegative_number (codegen_context_t* context, double value) {
    assert (context != NULL);

    fprintf (context->output_file, "PUSH %.17g\n", value);
}

int is_comparison_operation (op_t operation) {
    return operation == OP_LT || operation == OP_GT || operation == OP_LE ||
           operation == OP_GE || operation == OP_EQ || operation == OP_NE;
}

const char* get_comparison_jump_instruction (op_t operation) {
    switch (operation) {
        case OP_LT: return "JB";
        case OP_GT: return "JA";
        case OP_LE: return "JBE";
        case OP_GE: return "JAE";
        case OP_EQ: return "JE";
        case OP_NE: return "JNE";
        default:    return NULL;
    }
}

const char* get_inverse_comparison_jump (op_t operation) { //на будущее
    switch (operation) {
        case OP_LT: return "JAE";
        case OP_GT: return "JBE";
        case OP_LE: return "JA";
        case OP_GE: return "JB";
        case OP_EQ: return "JNE";
        case OP_NE: return "JE";
        default: return NULL;
    }
}
