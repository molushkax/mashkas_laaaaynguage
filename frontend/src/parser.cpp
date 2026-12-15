#include "../include/parser.h"

/*
    Grammar    ::= Assignment EOF
    Assignment ::= Expression ( '=' Assignment )?
    Expression ::= Term ( ('+' | '-') Term )*
    Term       ::= Unary ( ('*' | '/') Unary )*
    Unary      ::= '-' Unary | '+' Unary | Power
    Power      ::= Atom ( '^' Unary )?
    Atom       ::= '(' Assignment ')' | Number | Variable
*/

token_t peek (const token_stream_t* stream) {
    if (stream->pos >= stream->size) return stream->data[stream->size - 1];
    return stream->data[stream->pos];
}

token_t consume (token_stream_t* stream) {
    return stream->data[stream->pos++];
}

void parser_error (const token_stream_t* stream) {
    token_t tok = peek (stream);
    printf ("Parse Error, stupid programmer you get token at pos %d\n", tok.start);
    abort ();
}

int is_op (token_t tok, op_t op) {
    return tok.type == TOK_OP && tok.value.op == op;
}

ast_node_t* parse_assignment (token_stream_t* stream) {
    ast_node_t* left = parse_expression (stream);

    if (is_op (peek (stream), OP_ASSIGN)) {
        if (left->type != AST_VAR) parser_error (stream);
        consume (stream);
        ast_node_t* right = parse_assignment (stream);
        return ast_make_op (OP_ASSIGN, left, right);
    }

    return left;
}

ast_node_t* parse_expression (token_stream_t* stream) {
    ast_node_t* left = parse_term (stream);

    while (peek (stream).type == TOK_OP &&
           (peek (stream).value.op == OP_ADD || peek (stream).value.op == OP_SUB)) {
        op_t op = consume (stream).value.op;
        ast_node_t* right = parse_term (stream);
        left = ast_make_op (op, left, right);
    }

    return left;
}

ast_node_t* parse_term (token_stream_t* stream) {
    ast_node_t* left = parse_unary (stream);

    while (peek (stream).type == TOK_OP &&
           (peek (stream).value.op == OP_MUL || peek (stream).value.op == OP_DIV)) {
        op_t op = consume (stream).value.op;
        ast_node_t* right = parse_unary (stream);
        left = ast_make_op (op, left, right);
    }

    return left;
}

ast_node_t* parse_unary (token_stream_t* stream) {
    token_t tok = peek (stream);

    if (is_op (tok, OP_SUB)) {
        consume (stream);
        ast_node_t* arg = parse_unary (stream);
        return ast_make_op (OP_SUB, ast_make_num (0), arg);
    }

    if (is_op (tok, OP_ADD)) {
        consume (stream);
        return parse_unary (stream);
    }

    return parse_power (stream);
}

ast_node_t* parse_power (token_stream_t* stream) {
    ast_node_t* left = parse_atom (stream);

    if (is_op (peek (stream), OP_POW)) {
        consume (stream);
        ast_node_t* right = parse_unary (stream);
        return ast_make_op (OP_POW, left, right);
    }

    return left;
}

ast_node_t* parse_atom (token_stream_t* stream) {
    token_t tok = peek (stream);

    if (is_op (tok, OP_LPAREN)) {
        consume (stream);
        ast_node_t* expr = parse_assignment (stream);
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
        return ast_make_var (tok.value.var_idx);
    }

    parser_error (stream);
    return NULL;
}

ast_node_t* parse_program (token_stream_t* stream) {
    ast_node_t* root = parse_assignment (stream);
    if (peek (stream).type != TOK_EOF) parser_error (stream);
    return root;
}
