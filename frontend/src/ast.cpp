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

    if (parent->first_child == NULL) {
        parent->first_child = child;
        return;
    }

    ast_node_t* last_child = parent->first_child;

    while (last_child->next_sibling != NULL) {
        last_child = last_child->next_sibling;
    }

    last_child->next_sibling = child;
}

void ast_free (ast_node_t* node) {
    if (node == NULL) return;

    ast_node_t* child = node->first_child;
    while (child != NULL) {
        ast_node_t* next = child->next_sibling;
        ast_free (child);
        child = next;
    }

    free (node);
}

ast_node_t* ast_make_assignment (ast_node_t* var_node, ast_node_t* expr_node) {
    assert (var_node != NULL);
    assert (expr_node != NULL);

    ast_node_t* node = ast_make_node (AST_ASSIGN);
    if (node) {
        ast_add_child (node, var_node);
        ast_add_child (node, expr_node);
    }

    return node;
}

ast_node_t* ast_get_child (const ast_node_t* node, size_t index) {
    if (node == NULL) return NULL;

    ast_node_t* child = node->first_child;
    while (child != NULL && index > 0) {
        child = child->next_sibling;
        index--;
    }

    return child;
}

size_t ast_count_children (const ast_node_t* node) {
    if (node == NULL) return 0;

    size_t count = 0;
    for (ast_node_t* child = node->first_child; child != NULL; child = child->next_sibling) {
        count++;
    }

    return count;
}

double ast_eval (const ast_node_t* node, token_stream_t* stream) {
    if (node == NULL) return 0;

    switch (node->type) {
        case AST_NUM: return node->value.num;
        case AST_VAR: return stream->vars[node->value.var_index].value;
        case AST_OP: {
            if (node->value.op == OP_ASSIGN) {
                double val = ast_eval (node->next_sibling, stream);
                stream->vars[node->first_child->value.var_index].value = val;
                return val;
            }

            double a = ast_eval (node->first_child,  stream);
            double b = node->next_sibling ? ast_eval (node->next_sibling, stream) : 0;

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
        case AST_WHILE:
            type_str = "while";
            shape = "ellipse";
            color = "\"#d4e842\"";
            break;
        case AST_FUNCTION:
            type_str = "function";
            snprintf (val_str, sizeof (val_str), "%s",
                      stream->vars[node->value.var_index].name);
            shape = "circle";
            color = "\"#4ee44e\"";
            break;

        case AST_PARAM:
            type_str = "param";
            snprintf (val_str, sizeof (val_str), "%s",
                      stream->vars[node->value.var_index].name);
            shape = "circle";
            color = "\"#3fc8f0\"";
            break;

        case AST_CALL:
            type_str = "call";
            snprintf (val_str, sizeof (val_str), "%s",
                      stream->vars[node->value.var_index].name);
            shape = "triangle";
            color = "\"#3fc8f0\"";
            break;
        case AST_RETURN:
            type_str = "return";
            shape = "ellipse";
            color = "\"#d4e842\"";
            break;
        case AST_MAIN:
            type_str = "main";
            shape = "circle";
            color = "\"#4ee4e4\"";
            break;
        case AST_PRINT:
            type_str = "print";
            shape = "ellipse";
            color = "\"#d4e842\"";
            break;
        case AST_KIRDIK:
            type_str = "kirdik";
            shape = "octagon";
            color = "\"#ff6666\"";
            break;
        case AST_HVAT:
            type_str = "hvat";
            shape = "ellipse";
            color = "\"#66ccff\"";
            break;
        default: break;
    }

    fprintf (out,
             "    n%zu [shape=%s, label=\"{type: %s | val: %s}\", style=filled, fillcolor=%s];\n",
             my_id, shape, type_str, val_str, color);

    for (ast_node_t* child = node->first_child; child != NULL; child = child->next_sibling) {
        size_t child_id = *id;
        fprintf (out, "    n%zu -> n%zu;\n", my_id, child_id);
        ast_dump_node (child, stream, out, id);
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
