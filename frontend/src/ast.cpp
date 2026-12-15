#include "../include/ast.h"
#include <math.h>

ast_node_t* ast_make_node (ast_node_type_t type) {
    ast_node_t* node = (ast_node_t*)calloc (1, sizeof (ast_node_t));
    if (node == NULL) return NULL;
    node->type = type;
    return node;
}

ast_node_t* ast_make_num (double val) {
    ast_node_t* node = ast_make_node (AST_NUM);
    if (node) node->value.num = val;
    return node;
}

ast_node_t* ast_make_var (int var_index) {
    ast_node_t* node = ast_make_node (AST_VAR);
    if (node) node->value.var_index = var_index;
    return node;
}

ast_node_t* ast_make_op (op_t op) {
    ast_node_t* node = ast_make_node (AST_OP);
    if (node) node->value.op = op;
    return node;
}

ast_node_t* ast_make_binary_operation (op_t op, ast_node_t* left, ast_node_t* right) {
    assert (left != NULL);
    assert (right != NULL);

    ast_node_t* node = ast_make_op (op);

    if (node) {
        ast_add_child (node, left);
        ast_add_child (node, right);
    }

    return node;
}

void ast_add_child (ast_node_t* parent, ast_node_t* child) {
    if (parent == NULL || child == NULL) return;

    if (parent->left == NULL) {
        parent->left = child;
        return;
    }

    ast_node_t* last_child = parent->left;

    while (last_child->right != NULL) {
        last_child = last_child->right;
    }

    last_child->right = child;
}

void ast_free (ast_node_t* node) {
    if (node == NULL) return;

    ast_free (node->left);
    ast_free (node->right);

    free (node);
}

double ast_eval (const ast_node_t* node, token_stream_t* stream) {
    if (node == NULL) return 0;

    switch (node->type) {
        case AST_NUM: return node->value.num;
        case AST_VAR: return stream->vars[node->value.var_index].value;
        case AST_OP: {
            if (node->value.op == OP_ASSIGN) {
                double val = ast_eval (node->right, stream);
                stream->vars[node->left->value.var_index].value = val;
                return val;
            }

            double a = ast_eval (node->left,  stream);
            double b = node->right ? ast_eval (node->right, stream) : 0;

            switch (node->value.op) {
                case OP_ADD: return a + b;
                case OP_SUB: return a - b;
                case OP_MUL: return a * b;
                case OP_DIV: return a / b;
                case OP_POW: return pow (a, b);
                default:     return 0;
            }
        }
        default: return 0;
    }
}

void ast_dump_node (const ast_node_t* node, const token_stream_t* stream,
                    FILE* out, size_t* id) {
    if (node == NULL) return;

    size_t my_id = (*id)++;
    const char* type_str = "?";
    char val_str[64] = "?";
    const char* shape = "box";
    const char* color = "white";

    switch (node->type) {
        case AST_PROGRAM:
            type_str = "program";
            shape = "circle";
            color = "\"#4ee4e4\"";
            break;

        case AST_IF:
            type_str = "if";
            shape = "ellipse";
            color = "\"#d4e842\"";
            break;

        case AST_BLOCK:
            type_str = "block";
            shape = "box";
            color = "\"#e4e4e4\"";
            break;

        case AST_ASSIGN:
            type_str = "assign";
            shape = "circle";
            color = "\"#d4e842\"";
            break;
        case AST_NUM:
            type_str = "NUM";
            snprintf (val_str, sizeof (val_str), "%lg", node->value.num);
            shape = "rect";
            color = "\"#36efc1\"";
            break;
        case AST_VAR:
            type_str = "VAR";
            snprintf (val_str, sizeof (val_str), "%s",
                      stream->vars[node->value.var_index].name);
            shape = "circle";
            color = "\"#ed81bc\"";
            break;
        case AST_OP:
            type_str = "OP";
            snprintf (val_str, sizeof (val_str), "%s", op_name (node->value.op));
            shape = "triangle";
            color = "\"#81b5ed\"";
            break;
        case AST_EXPR_STATEMENT:
            type_str = "expression";
            shape = "box";
            color = "\"#e4e4e4\"";
            break;
        default: break;
    }

    fprintf (out,
             "    n%zu [shape=%s, label=\"{type: %s | val: %s}\", style=filled, fillcolor=%s];\n",
             my_id, shape, type_str, val_str, color);

    if (node->left) {
        size_t lid = *id;
        fprintf (out, "    n%zu -> n%zu;\n", my_id, lid);
        ast_dump_node (node->left, stream, out, id);
    }
    if (node->right) {
        size_t rid = *id;
        fprintf (out, "    n%zu -> n%zu;\n", my_id, rid);
        ast_dump_node (node->right, stream, out, id);
    }
}

void ast_dump_dot (const ast_node_t* node, const token_stream_t* stream,
                   const char* filename) {
    if (node == NULL || filename == NULL) return;

    FILE* out = fopen (filename, "w");
    if (out == NULL) return;

    fprintf (out, "digraph AST {\n");
    fprintf (out, "    node [shape=box, fontsize=12];\n");
    fprintf (out, "    graph [overlap=false, splines=true];\n");
    size_t id = 0;
    ast_dump_node (node, stream, out, &id);
    fprintf (out, "}\n");
    fclose (out);
}
