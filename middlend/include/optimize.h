#ifndef _OPTIMIZE_H_
#define _OPTIMIZE_H_

#include "../../frontend/include/ast.h"

ast_node_t* optimize_const (ast_node_t* node, int* n);
ast_node_t* optimize    (ast_node_t* diff_root);

#endif
