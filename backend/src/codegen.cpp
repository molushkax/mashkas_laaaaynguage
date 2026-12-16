#include "../include/codegen.h"
#include "../include/asm_writer.h"
#include <stdio.h>
#include <math.h>
#include <assert.h>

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
                left_node->value.num == 0 && right_node != NULL && right_node->type == AST_NUM) {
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
                        numerator->value.num == 1 && denominator->value.num == 2) {
                        is_square_root_case = 1;
                    }
                }

                if (is_square_root_case) {
                    emit_expression (context, left_node);
                    emit_command_no_args (context, "SQRT");
                    break;
                }

                if (right_node != NULL && right_node->type == AST_NUM &&
                    right_node->value.num > 0 && right_node->value.num == (int)right_node->value.num) {
                    int exponent = (int)right_node->value.num;

                    if (exponent == 1) {
                        emit_expression (context, left_node);
                        break;
                    }

                    emit_expression (context, left_node);

                    for (int i = 0; i < exponent; i++) {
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

        default: {
            fprintf (stderr, "Codegen: unexpected expression node type %d\n", node->type);
        }
    }
}
