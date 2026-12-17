#include "../include/optimize.h"
#include "../../frontend/include/ast.h"
#include "../../frontend/include/tokens.h"
#include <math.h>

ast_node_t* optimize_const (ast_node_t* node, int* n) {
    assert (node != NULL);
    assert (n != NULL);

    ast_node_t* left  = ast_get_child(node, 0);
    ast_node_t* right = ast_get_child(node, 1);

    if (left)  left  = optimize_const (left,  n);
    if (right) right = optimize_const (right, n);

    if (node->type == AST_OP && left->type == AST_NUM && right->type == AST_NUM &&
        ast_get_child(left, 0) == NULL && ast_get_child(left, 1) == NULL && ast_get_child(right, 1) == NULL && ast_get_child(right, 0) == NULL) {
        switch (node->value.op) {
            case OP_ADD: node->value.num = left->value.num + right->value.num; break;
            case OP_SUB: node->value.num = left->value.num - right->value.num; break;
            case OP_MUL: node->value.num = left->value.num * right->value.num; break;
            case OP_DIV: node->value.num = left->value.num / right->value.num; break;
            case OP_POW: node->value.num = pow (left->value.num, right->value.num); break;
            default: break;
        }

        node->type = AST_NUM;
        ast_free (right);
        ast_free (left);
        node->first_child = NULL;
        left = NULL;
        right = NULL;

        (*n)++;
        return node;
    }

    return node;
}

ast_node_t* optimize (ast_node_t* diff_root) {
    assert (diff_root != NULL);

    int n = 1;

    while (n > 0) {
        n = 0;
        diff_root = optimize_const (diff_root, &n);
    }

    return diff_root;
}
