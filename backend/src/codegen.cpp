#include "../include/codegen.h"
#include "../include/asm_writer.h"
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <stdbool.h>

void emit_expression (codegen_context_t* context, const ast_node_t* node) { // для выражений генератор
    assert (context != NULL);

    if (node == NULL) {
        fprintf (stderr, "Error with node\n");
        return;
    }

    switch (node->type) {
        case AST_NUM: {
            emit_push_number (context, node->value.num);
            break;
        }

        case AST_HVAT: {
            emit_command_no_args (context, "IN");
            break;
        }

        case AST_VAR: {
            int ram_address = context->variable_ram_addresses[node->value.var_index];
            emit_command_with_number (context, "PUSHM", ram_address);
            break;
        }

        case AST_OP: {
            op_t operation = node->value.op;
            ast_node_t* left_node = ast_get_child (node, 0);
            ast_node_t* right_node = ast_get_child (node, 1);

            if (operation == OP_SUB && left_node != NULL && left_node->type == AST_NUM &&
                equal_double (left_node->value.num, 0) && right_node != NULL && right_node->type == AST_NUM) {
                emit_push_number (context, -right_node->value.num);
                break;
            }

            if (operation == OP_POW) {
                int is_square_root_case = 0;

                if (right_node != NULL && right_node->type == AST_NUM &&
                    fabs (right_node->value.num - 0.5) < 1e-10) {
                    is_square_root_case = 1;
                }

                if (right_node != NULL && right_node->type == AST_OP && right_node->value.op == OP_DIV) {
                    ast_node_t* numerator = ast_get_child (right_node, 0);
                    ast_node_t* denominator = ast_get_child (right_node, 1);

                    if (numerator != NULL && numerator->type == AST_NUM &&
                        denominator != NULL && denominator->type == AST_NUM &&
                        equal_double (numerator->value.num, 1) && equal_double (denominator->value.num, 2)) {
                        is_square_root_case = 1;
                    }
                }

                if (is_square_root_case) {
                    emit_expression (context, left_node);
                    emit_command_no_args (context, "SQRT");
                    break;
                }

                if (right_node != NULL && right_node->type == AST_NUM &&
                    right_node->value.num > 0 && equal_double (right_node->value.num, (int)right_node->value.num)) {
                    int exponent = (int)right_node->value.num;

                    if (exponent == 1) {
                        emit_expression (context, left_node);
                        break;
                    }

                    emit_expression (context, left_node);

                    for (int i = 1; i < exponent; i++) {
                        emit_expression (context, left_node);
                        emit_command_no_args (context, "MUL");
                    }

                    break;
                }

                fprintf (stderr, "Error with pow\n");
                break;
            }

            if (is_comparison_operation (operation)) {
                char true_label[32] = {};
                char end_label[32] = {};

                generate_label_name (context, true_label);
                generate_label_name (context, end_label);

                emit_expression (context, left_node);
                emit_expression (context, right_node);

                emit_command_with_label (context, get_comparison_jump_instruction (operation), true_label);
                emit_command_with_number (context, "PUSH", 0);
                emit_command_with_label (context, "JMP", end_label);

                emit_label (context, true_label);
                emit_command_with_number (context, "PUSH", 1);

                emit_label (context, end_label);
                break;
            }

            emit_expression (context, left_node);
            emit_expression (context, right_node);

            switch (operation) {
                case OP_ADD: emit_command_no_args (context, "ADD"); break;
                case OP_SUB: emit_command_no_args (context, "SUB"); break;
                case OP_MUL: emit_command_no_args (context, "MUL"); break;
                case OP_DIV: emit_command_no_args (context, "DIV"); break;
                default:
                    fprintf (stderr, "Codegen: unsupported arithmetic operation\n");
            }
            break;
        }

        case AST_CALL: {
            const char* function_name = context->token_stream->vars[node->value.var_index].name;

            for (ast_node_t* argument = node->first_child; argument != NULL; argument = argument->next_sibling) {
                emit_expression (context, argument);
            }

            char function_label[128] = {};
            snprintf (function_label, sizeof (function_label), "func_%s", function_name);

            emit_command_with_label (context, "CALL", function_label);
            break;
        }

        default: {
            fprintf (stderr, "Codegen: unexpected expression node type %d\n", node->type);
        }
    }
}

void emit_if_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    ast_node_t* condition_node = ast_get_child (node, 0);
    ast_node_t* then_branch_node = ast_get_child (node, 1);
    ast_node_t* else_branch_node = ast_get_child (node, 2);

    if (condition_node == NULL || then_branch_node == NULL) {
        fprintf (stderr, "Codegen: strange if\n");
        return;
    }

    char else_label[32] = {};
    generate_label_name (context, else_label);

    int condition_is_simple_comparison = (condition_node->type == AST_OP &&
                                          is_comparison_operation (condition_node->value.op));

    if (condition_is_simple_comparison) {
        ast_node_t* comparison_left  = ast_get_child (condition_node, 0);
        ast_node_t* comparison_right = ast_get_child (condition_node, 1);

        emit_expression (context, comparison_left);
        emit_expression (context, comparison_right);
        emit_command_with_label (context, get_inverse_comparison_jump (condition_node->value.op),
                                 else_label);
        emit_block_statement    (context, then_branch_node);
    }

    else {
        emit_expression          (context, condition_node);
        emit_command_with_number (context, "PUSH", 0);
        emit_command_with_label  (context, "JE", else_label);
        emit_block_statement     (context, then_branch_node);
    }

    if (else_branch_node != NULL) {
        char end_label[32] = {};

        generate_label_name     (context, end_label);
        emit_command_with_label (context, "JMP", end_label);
        emit_label              (context, else_label);
        emit_statement          (context, else_branch_node);
        emit_label              (context, end_label);
    }

    else {
        emit_label (context, else_label);
    }
}

void emit_while_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    ast_node_t* condition_node = ast_get_child (node, 0);
    ast_node_t* body_node      = ast_get_child (node, 1);

    if (condition_node == NULL || body_node == NULL) {
        fprintf (stderr, "Codegen: strange while\n");
        return;
    }

    char loop_start_label[32] = {};
    char loop_end_label[32]   = {};

    generate_label_name (context, loop_start_label);
    generate_label_name (context, loop_end_label);

    emit_label (context, loop_start_label);

    int condition_is_simple_comparison = (condition_node->type == AST_OP &&
                                          is_comparison_operation (condition_node->value.op));

    if (condition_is_simple_comparison) {
        ast_node_t* comparison_left  = ast_get_child (condition_node, 0);
        ast_node_t* comparison_right = ast_get_child (condition_node, 1);

        emit_expression (context, comparison_left);
        emit_expression (context, comparison_right);
        emit_command_with_label (context, get_inverse_comparison_jump (condition_node->value.op),
                                 loop_end_label);
    }

    else {
        emit_expression (context, condition_node);
        emit_command_with_number (context, "PUSH", 0);
        emit_command_with_label (context, "JE", loop_end_label);
    }

    emit_block_statement (context, body_node);
    emit_command_with_label (context, "JMP", loop_start_label);
    emit_label (context, loop_end_label);
}

void emit_block_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    if (node == NULL) return;

    if (node->type == AST_BLOCK) {
        for (ast_node_t* child = node->first_child; child != NULL; child = child->next_sibling) {
            emit_statement (context, child);
        }
    }

    else {
        emit_statement (context, node);
    }
}

void emit_assignment (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    ast_node_t* variable_node   = ast_get_child (node, 0);
    ast_node_t* expression_node = ast_get_child (node, 1);

    if (variable_node == NULL || expression_node == NULL) {
        fprintf (stderr, "Codegen: assignment is strange\n");
        return;
    }

    int ram_address = context->variable_ram_addresses[variable_node->value.var_index];

    emit_expression (context, expression_node);
    emit_command_with_number (context, "POPM", ram_address);
}

void emit_print_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    ast_node_t* expression_node = ast_get_child (node, 0);

    if (expression_node == NULL) {
        fprintf (stderr, "Codegen: strange print\n");
        return;
    }

    emit_expression (context, expression_node);
    emit_command_no_args (context, "OUT");
}

void emit_kirdik_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    emit_command_no_args (context, "HLT");
}

void emit_return_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    if (!context->in_function) {
        fprintf (stderr, "Codegen: return outside of function\n");
        return;
    }

    ast_node_t* expression_node = ast_get_child (node, 0);

    if (expression_node != NULL) {
        emit_expression (context, expression_node);
    }

    else {
        emit_push_number (context, 0);
    }

    emit_command_no_args (context, "RET");
}

void emit_function_declaration (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    const char* function_name = context->token_stream->vars[node->value.var_index].name;

    char function_label[128] = {};
    snprintf (function_label, sizeof (function_label), "func_%s", function_name);

    emit_label (context, function_label);

    ast_node_t* parameters[32] = {};
    int parameter_count = 0;
    ast_node_t* body_node = NULL;

    for (ast_node_t* child = node->first_child; child != NULL; child = child->next_sibling) {
        if (child->type == AST_PARAM && parameter_count < 32) {
            parameters[parameter_count++] = child;
        }

        else if (child->type == AST_BLOCK) {
            body_node = child;
        }
    }

    //в обратном порядке снимаем
    for (int i = parameter_count - 1; i >= 0; i--) {
        int ram_address = context->variable_ram_addresses[parameters[i]->value.var_index];
        emit_command_with_number (context, "POPM", ram_address);
    }

    int was_inside_function = context->in_function;
    context->in_function = 1;

    if (body_node != NULL) {
        emit_block_statement (context, body_node);
    }

    emit_push_number (context, 0);
    emit_command_no_args (context, "RET");

    context->in_function = was_inside_function;
}

void emit_expression_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    ast_node_t* expression_node = ast_get_child (node, 0);
    if (expression_node == NULL) return;

    if (expression_node->type == AST_ASSIGN) {
        emit_assignment (context, expression_node);
        return;
    }

    emit_expression (context, expression_node);

    emit_command_with_number (context, "POP", 1);
}

void emit_statement (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    if (node == NULL) return;

    switch (node->type) {
        case AST_IF:     emit_if_statement (context, node); break;
        case AST_WHILE:  emit_while_statement (context, node); break;
        case AST_BLOCK:  emit_block_statement (context, node); break;
        case AST_ASSIGN: emit_assignment (context, node); break;
        case AST_PRINT:  emit_print_statement (context, node); break;
        case AST_EXPR_STATEMENT: emit_expression_statement (context, node); break;
        case AST_MAIN:   emit_main_block (context, node); break;
        case AST_RETURN: emit_return_statement (context, node); break;
        case AST_KIRDIK: emit_kirdik_statement (context, node); break;
        default: {
            fprintf (stderr, "Codegen: unexpected statement node type %d\n", node->type);
        }
    }
}

void emit_main_block (codegen_context_t* context, const ast_node_t* node) {
    assert (context != NULL);
    assert (node != NULL);

    for (ast_node_t* child = node->first_child; child != NULL; child = child->next_sibling) {
        emit_statement (context, child);
    }
}

int generate_program (const ast_node_t* program_root, const token_stream_t* token_stream,
                      const char* output_path) {
    assert (program_root != NULL);
    assert (token_stream != NULL);
    assert (output_path != NULL);

    FILE* output_file = fopen (output_path, "w");
    if (output_file == NULL) {
        fprintf (stderr, "Codegen: cannot open output file\n");
        return -1;
    }

    codegen_context_t context = {};
    context.output_file = output_file;
    context.token_stream = token_stream;
    context.next_label_number = 0;

    for (size_t variable_index = 0; variable_index < token_stream->var_count; variable_index++) {
        context.variable_ram_addresses[variable_index] = (int)(16 + variable_index); // тип первые для принт и дро
    }

    fprintf (output_file, "; generated by mashka's codegen\n\n");

    for (ast_node_t* child  =program_root->first_child; child != NULL; child = child->next_sibling) {
        if (child->type == AST_FUNCTION) continue;

        if (child->type == AST_MAIN) {
            emit_main_block (&context, child);
        }

        else {
            emit_statement (&context, child);
        }
    }

    emit_command_no_args (&context, "HLT");

    for (ast_node_t* child  =program_root->first_child; child != NULL; child = child->next_sibling) {
        if (child->type == AST_FUNCTION) {
            emit_function_declaration (&context, child);
        }
    }

    fclose (output_file);

    return 0;
}

bool equal_double (double a, double b) {
    if (fabs (a - b) < 0.0000001) return true;
    return false;
}
