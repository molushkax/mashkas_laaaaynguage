#include "../include/ast.h"
#include <math.h>

ast_node_t* ast_make_num (double val) {
    ast_node_t* n = (ast_node_t*)calloc (1, sizeof (ast_node_t));
    if (n == NULL) return NULL;
    n->type = AST_NUM;
    n->value.num = val;
    return n;
}

ast_node_t* ast_make_var (int var_idx) {
    ast_node_t* n = (ast_node_t*)calloc (1, sizeof (ast_node_t));
    if (n == NULL) return NULL;
    n->type = AST_VAR;
    n->value.var_idx = var_idx;
    return n;
}

ast_node_t* ast_make_op (op_t op, ast_node_t* left, ast_node_t* right) {
    ast_node_t* n = (ast_node_t*)calloc (1, sizeof (ast_node_t));
    if (n == NULL) { ast_free (left); ast_free (right); return NULL; }
    n->type = AST_OP;
    n->value.op = op;
    n->left = left;
    n->right = right;
    return n;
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
        case AST_VAR: return stream->vars[node->value.var_idx].value;
        case AST_OP: {
            if (node->value.op == OP_ASSIGN) {
                double val = ast_eval (node->right, stream);
                stream->vars[node->left->value.var_idx].value = val;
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
        case AST_NUM:
            type_str = "NUM";
            snprintf (val_str, sizeof (val_str), "%lg", node->value.num);
            shape = "rect";
            color = "\"#36efc1\"";
            break;
        case AST_VAR:
            type_str = "VAR";
            snprintf (val_str, sizeof (val_str), "%s",
                      stream->vars[node->value.var_idx].name);
            shape = "circle";
            color = "\"#ed81bc\"";
            break;
        case AST_OP:
            type_str = "OP";
            snprintf (val_str, sizeof (val_str), "%s", op_name (node->value.op));
            shape = "triangle";
            color = "\"#81b5ed\"";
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
