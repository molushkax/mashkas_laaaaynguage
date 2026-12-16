#include "../include/parser.h"

token_t peek (const token_stream_t* stream) {
    assert (stream != NULL);

    if (stream->pos >= stream->size) return stream->data[stream->size - 1];
    return stream->data[stream->pos];
}

token_t consume (token_stream_t* stream) {
    assert (stream != NULL);

    return stream->data[stream->pos++];
}

void parser_error (const token_stream_t* stream) {
    assert (stream != NULL);

    token_t tok = peek (stream);
    printf ("Parse Error, stupid programmer you get token at pos %d\n", tok.start);
    abort ();
}

int is_op (token_t tok, op_t op) {
    return tok.type == TOK_OP && tok.value.op == op;
}

void expect_op (token_stream_t* stream, op_t op) {
    assert (stream != NULL);

    if (!is_op (peek (stream), op)) parser_error (stream);
    consume (stream);
}

ast_node_t* parse_program (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* program_node = ast_make_node (AST_PROGRAM);

    while (peek (stream).type != TOK_EOF) {
        if (is_op (peek (stream), OP_MAIN)) {
            ast_add_child (program_node, parse_main_program (stream));
        }

        else {
            ast_add_child (program_node, parse_statement (stream));
        }
    }

    return program_node;
}

ast_node_t* parse_statement (token_stream_t* stream) {
    assert (stream != NULL);

    token_t tok = peek (stream);

    if (tok.type == TOK_FUNC_DECL) {
        return parse_function_declaration (stream);
    }

    if (is_op (tok, OP_IF)) {
        return parse_if_statement (stream);
    }

    if (is_op (tok, OP_WHILE)) {
        return parse_while_statement (stream);
    }

    if (is_op (tok, OP_RETURN)) {
        return parse_return_statement (stream);
    }

    if (is_op (tok, OP_PRINT)) {
        return parse_print_statement (stream);
    }

    if (is_op (tok, OP_KIRDIK)) {
        return parse_kirdik_statement (stream);
    }

    if (is_op (tok, OP_LBRACE)) {
        return parse_block (stream);
    }

    if (tok.type == TOK_VAR && stream->pos + 1 < stream->size) {
        token_t next_tok = stream->data[stream->pos + 1];
        if (is_op (next_tok, OP_ASSIGN)) {
            return parse_assignment_statement (stream);
        }
    }

    return parse_expression_statement (stream);
}

ast_node_t* parse_main_program (token_stream_t* stream) {
    assert (stream != NULL);

    expect_op (stream, OP_MAIN);

    ast_node_t* main_node = ast_make_node (AST_MAIN);

    while (peek (stream).type != TOK_EOF && !is_op (peek (stream), OP_ENDMAIN)) {
        ast_add_child (main_node, parse_statement (stream));
    }

    expect_op (stream, OP_ENDMAIN);

    return main_node;
}

ast_node_t* parse_if_statement (token_stream_t* stream) {
    expect_op (stream, OP_IF);

    ast_node_t* if_node = ast_make_node (AST_IF);

    expect_op (stream, OP_LPAREN);
    ast_add_child (if_node, parse_expression (stream));
    expect_op (stream, OP_RPAREN);

    ast_add_child (if_node, parse_block (stream));

    if (is_op (peek (stream), OP_ELSE)) {
        consume (stream);

        if (is_op (peek (stream), OP_IF)) {
            ast_add_child (if_node, parse_if_statement (stream));
        }

        else {
            ast_add_child (if_node, parse_block (stream));
        }
    }

    return if_node;
}

ast_node_t* parse_while_statement (token_stream_t* stream) {
    expect_op (stream, OP_WHILE);

    ast_node_t* while_node = ast_make_node (AST_WHILE);

    expect_op (stream, OP_LPAREN);
    ast_add_child (while_node, parse_expression (stream));
    expect_op (stream, OP_RPAREN);

    ast_add_child (while_node, parse_block (stream));

    return while_node;
}

ast_node_t* parse_function_declaration (token_stream_t* stream) {
    assert (stream != NULL);

    token_t func_tok = consume (stream);

    ast_node_t* func_node = ast_make_node (AST_FUNCTION);
    func_node->value.var_index = func_tok.value.var_index;

    expect_op (stream, OP_LPAREN);

    while (!is_op (peek (stream), OP_RPAREN)) {
        token_t param_tok = consume (stream);
        if (param_tok.type != TOK_VAR) parser_error (stream);

        ast_node_t* param_node = ast_make_node (AST_PARAM);
        param_node->value.var_index = param_tok.value.var_index;
        ast_add_child (func_node, param_node);

        if (is_op (peek (stream), OP_COMMA)) {
            consume (stream);
        }

        else break;
    }

    expect_op (stream, OP_RPAREN);
    ast_add_child (func_node, parse_block (stream));

    return func_node;
}

ast_node_t* parse_return_statement (token_stream_t* stream) {
    assert (stream != NULL);

    expect_op (stream, OP_RETURN);

    ast_node_t* return_node = ast_make_node (AST_RETURN);

    if (!is_op (peek (stream), OP_SEMI)) {
        ast_add_child (return_node, parse_expression (stream));
    }

    expect_op (stream, OP_SEMI);

    return return_node;
}

ast_node_t* parse_print_statement (token_stream_t* stream) {
    assert (stream != NULL);

    expect_op (stream, OP_PRINT);

    ast_node_t* print_node = ast_make_node (AST_PRINT);

    expect_op (stream, OP_LPAREN);
    ast_add_child (print_node, parse_expression (stream));
    expect_op (stream, OP_RPAREN);
    expect_op (stream, OP_SEMI);

    return print_node;
}

ast_node_t* parse_kirdik_statement (token_stream_t* stream) {
    assert (stream != NULL);

    expect_op (stream, OP_KIRDIK);
    expect_op (stream, OP_SEMI);

    return ast_make_node (AST_KIRDIK);
}

ast_node_t* parse_block (token_stream_t* stream) {
    assert (stream != NULL);

    expect_op (stream, OP_LBRACE);

    ast_node_t* block_node = ast_make_node (AST_BLOCK);

    while (peek (stream).type != TOK_EOF && !is_op (peek (stream), OP_RBRACE)) {
        ast_add_child (block_node, parse_statement (stream));
    }

    expect_op (stream, OP_RBRACE);
    return block_node;
}

ast_node_t* parse_assignment_statement (token_stream_t* stream) {
    assert (stream != NULL);

    token_t var_tok = consume (stream);
    if (var_tok.type != TOK_VAR) parser_error (stream);

    ast_node_t* var_node = ast_make_var (var_tok.value.var_index);

    expect_op (stream, OP_ASSIGN);
    ast_node_t* expr_node = parse_expression (stream);
    expect_op (stream, OP_SEMI);

    return ast_make_assignment (var_node, expr_node);
}

ast_node_t* parse_expression_statement (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* stmt_node = ast_make_node (AST_EXPR_STATEMENT);
    ast_add_child (stmt_node, parse_expression (stream));
    expect_op (stream, OP_SEMI);

    return stmt_node;
}

ast_node_t* parse_expression (token_stream_t* stream) {
    assert (stream != NULL);

    return parse_comparison (stream);
}

ast_node_t* parse_comparison (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* left = parse_additive (stream);

    while (peek (stream).type == TOK_OP &&
           (peek (stream).value.op == OP_LT || peek (stream).value.op == OP_GT ||
            peek (stream).value.op == OP_LE || peek (stream).value.op == OP_GE ||
            peek (stream).value.op == OP_EQ || peek (stream).value.op == OP_NE)) {
        op_t op = consume (stream).value.op;
        ast_node_t* right = parse_additive (stream);
        left = ast_make_binary_operation (op, left, right);
    }

    return left;
}

ast_node_t* parse_additive (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* left = parse_term (stream);

    while (peek (stream).type == TOK_OP &&
           (peek (stream).value.op == OP_ADD || peek (stream).value.op == OP_SUB)) {
        op_t op = consume (stream).value.op;
        ast_node_t* right = parse_term (stream);
        left = ast_make_binary_operation (op, left, right);
    }

    return left;
}

ast_node_t* parse_term (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* left = parse_unary (stream);

    while (peek (stream).type == TOK_OP &&
           (peek (stream).value.op == OP_MUL || peek (stream).value.op == OP_DIV)) {
        op_t op = consume (stream).value.op;
        ast_node_t* right = parse_unary (stream);
        left = ast_make_binary_operation (op, left, right);
    }

    return left;
}

ast_node_t* parse_unary (token_stream_t* stream) {
    assert (stream != NULL);

    token_t tok = peek (stream);

    if (is_op (tok, OP_SUB)) {
        consume (stream);
        ast_node_t* arg = parse_unary (stream);
        return ast_make_binary_operation (OP_SUB, ast_make_num (0), arg);
    }

    if (is_op (tok, OP_ADD)) {
        consume (stream);
        return parse_unary (stream);
    }

    return parse_power (stream);
}

ast_node_t* parse_power (token_stream_t* stream) {
    assert (stream != NULL);

    ast_node_t* left = parse_atom (stream);

    if (is_op (peek (stream), OP_POW)) {
        consume (stream);
        ast_node_t* right = parse_unary (stream);
        return ast_make_binary_operation (OP_POW, left, right);
    }

    return left;
}

ast_node_t* parse_atom (token_stream_t* stream) {
    assert (stream != NULL);

    token_t tok = peek (stream);

    if (is_op (tok, OP_LPAREN)) {
        consume (stream);
        ast_node_t* expr = parse_expression (stream);
        if (!is_op (peek (stream), OP_RPAREN)) parser_error (stream);
        consume (stream);
        return expr;
    }

    if (tok.type == TOK_NUM) {
        consume (stream);
        return ast_make_num (tok.value.num);
    }

    if (tok.type == TOK_VAR) {
        consume (stream);

        if (is_op (peek (stream), OP_LPAREN)) {
            consume (stream);

            ast_node_t* call_node = ast_make_node (AST_CALL);
            call_node->value.var_index = tok.value.var_index;

            while (!is_op (peek (stream), OP_RPAREN)) {
                ast_add_child (call_node, parse_expression (stream));

                if (is_op (peek (stream), OP_COMMA)) {
                    consume (stream);
                }

                else break;
            }

            expect_op (stream, OP_RPAREN);
            return call_node;
        }

        return ast_make_var (tok.value.var_index);
    }

    if (is_op (tok, OP_HVAT)) {
        consume (stream);
        return ast_make_node (AST_HVAT);
    }

    parser_error (stream);
    return NULL;
}


