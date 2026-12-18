#include "../include/tokens.h"

char* read_whole_file (const char* path) {
    assert (path != NULL);

    FILE* file = fopen (path, "rb");
    if (file == NULL) return NULL;

    fseek (file, 0, SEEK_END);
    size_t file_size = ftell (file);
    fseek (file, 0, SEEK_SET);

    char* buffer = (char*)calloc ((size_t)file_size + 1, sizeof (char));
    if (buffer == NULL) {
        fclose (file);
        return NULL;
    }

    size_t bytes_read = fread (buffer, 1, (size_t)file_size, file);
    buffer[bytes_read] = '\0';

    fclose (file);

    return buffer;
}

void token_stream_init (token_stream_t* stream) {
    assert (stream != NULL);

    stream->data = (token_t*)calloc (INIT_TOKENS_CAP, sizeof (token_t));
    stream->size = 0;
    stream->capacity = INIT_TOKENS_CAP;
    stream->pos = 0;
    stream->var_count = 0;
    stream->current_function = 0;
    stream->scope_counter = 1;
    stream->body_depth = -1;
}

void token_stream_push (token_stream_t* stream, token_t tok) {
    assert (stream != NULL);

    if (stream->size == stream->capacity) {
        stream->capacity *= 2;
        stream->data = (token_t*)realloc (stream->data,
                                          sizeof (token_t) * stream->capacity);
    }

    stream->data[stream->size++] = tok;
}

void token_stream_free (token_stream_t* stream) {
    assert (stream != NULL);

    free (stream->data);
    stream->data = NULL;
    stream->size = 0;
    stream->capacity = 0;
    stream->pos = 0;
    stream->var_count = 0;
}

int variable_get_scope (const token_stream_t* stream, int var_index) {
    assert (stream != NULL);

    if (var_index < 0 || (size_t)var_index >= stream->var_count) return -1;

    return stream->vars[var_index].scope;
}

int find_in_scope (token_stream_t* s, int scope, const char* name) {
    assert (s != NULL);
    assert (name != NULL);

    for (size_t i = 0; i < s->var_count; i++) {
        if (s->vars[i].scope == scope && strcmp (s->vars[i].name, name) == 0) {
            return (int)i;
        }
    }

    return -1;
}

int declare_in_scope (token_stream_t* s, int scope, const char* name) {
    assert (s != NULL);
    assert (name != NULL);

    if (s->var_count >= MAX_VARS) {
        printf ("Too many variables, maximum is %d\n", MAX_VARS);
        abort();
    }

    int i = (int)s->var_count++;
    strncpy (s->vars[i].name, name, MAX_VAR_NAME_LEN - 1);
    s->vars[i].name[MAX_VAR_NAME_LEN - 1] = '\0';
    s->vars[i].value = 0;
    s->vars[i].scope = scope;

    return i;
}

void lexer_error (const char* source, int position) {
    assert (source != NULL);

    printf ("Lexical Error, stupid programmer you get str[%d] = <%c>, it's unnormal\n",
            position, source[position]);
    abort ();
}

token_t make_number (double val, int position) {
    token_t tok = {};

    tok.type = TOK_NUM;
    tok.value.num = val;
    tok.start = position;

    return tok;
}

token_t make_variable (int var_index, int position) {
    token_t tok = {};

    tok.type = TOK_VAR;
    tok.value.var_index = var_index;
    tok.start = position;

    return tok;
}

token_t make_operation (op_t op, int position) {
    token_t tok = {};

    tok.type = TOK_OP;
    tok.value.op = op;
    tok.start = position;

    return tok;
}

token_t make_eof (int position) {
    token_t tok = {};

    tok.type = TOK_EOF;
    tok.value.num = 0;
    tok.start = position;

    return tok;
}

void skip_whitespace (const char* source, int* position) {
    assert (source != NULL);
    assert (position != NULL);

    while (source[*position] && isspace ((unsigned char)source[*position])) (*position)++;
}

token_t read_number (const char* source, int* position) {
    assert (source != NULL);
    assert (position != NULL);

    int start = *position;
    double val = 0;

    while (isdigit ((unsigned char)source[*position])) {
        val = val * 10 + (source[*position] - '0');
        (*position)++;
    }

    if (source[*position] == '.') {
        (*position)++;
        double frac = 0;
        double div  = 1;

        while (isdigit ((unsigned char)source[*position])) {
            frac = frac * 10 + (source[*position] - '0');
            div *= 10;
            (*position)++;
        }

        val += frac / div;
    }

    return make_number (val, start);
}

token_t read_variable (const char* source, int* position, token_stream_t* stream) {
    assert (source != NULL);
    assert (position != NULL);
    assert (stream != NULL);

    int start = *position;

    while (isalnum ((unsigned char)source[*position]) || source[*position] == '_') (*position)++;

    int len = *position - start;
    if (len <= 0 || len > MAX_VAR_NAME_LEN - 1) lexer_error (source, start);

    char name[MAX_VAR_NAME_LEN];
    memcpy (name, source + start, len);
    name[len] = '\0';

    for (int i = 0; i < N_KEYWORDS; i++) {
        if (strcmp (name, keywords[i].name) == 0) {
            op_t op = keywords[i].operation;

            if (op == OP_MAIN) {
                stream->current_function = stream->scope_counter++;
                stream->body_depth = -1;
            }

            else if (op == OP_ENDMAIN) {
                stream->current_function = 0;
                stream->body_depth = -1;
            }

            else if (op == OP_LBRACE) {
                if (stream->body_depth >= 0) stream->body_depth++;
            }

            else if (op == OP_RBRACE) {
                if (stream->body_depth > 0) {
                    stream->body_depth--;
                    if (stream->body_depth == 0) {
                        stream->current_function = 0;
                        stream->body_depth = -1;
                    }
                }
            }

            return make_operation (op, start);
        }
    }

    int has_chem_prefix = (strncmp (name, "chem_", 5) == 0);
    int has_if_suffix   = (len >= 8) && (strcmp (name + len - 3, "_if") == 0);

    if (has_chem_prefix && has_if_suffix) return make_operation (OP_IF, start);

    int has_kruti_prefix = (strncmp (name, "kruti_", 6) == 0);
    int has_baraban_suffix = (len >= 13) && (strcmp (name + len - 8, "_baraban") == 0);

    if (has_kruti_prefix && has_baraban_suffix) return make_operation (OP_WHILE, start);

    int has_shaman_prefix = (strncmp (name, "shaman_", 7) == 0);
    int has_vstanem_suffix = (len >= 16) && (strcmp (name + len - 8, "_vstanem") == 0);

    if (has_shaman_prefix && has_vstanem_suffix) {
        int func_name_len = len - 7 - 8;
        if (func_name_len <= 0 || func_name_len > MAX_VAR_NAME_LEN - 1) {
            lexer_error (source, start);
        }

        char func_name[MAX_VAR_NAME_LEN];
        memcpy (func_name, name + 7, func_name_len);
        func_name[func_name_len] = '\0';

        int func_index = find_in_scope (stream, 0, func_name);
        if (func_index < 0) func_index = declare_in_scope (stream, 0, func_name);

        stream->current_function = stream->scope_counter++;
        stream->body_depth = 0;

        token_t tok = {};
        tok.type = TOK_FUNC_DECL;
        tok.value.var_index = func_index;
        tok.start = start;
        return tok;
    }

    int is_param = (stream->body_depth == 0 && stream->current_function > 0);

    int index = -1000;

    if (is_param) {
        index = find_in_scope (stream, stream->current_function, name);
        if (index < 0) index = declare_in_scope (stream, stream->current_function, name);
    }

    else {
        index = find_in_scope (stream, stream->current_function, name);
        if (index < 0 && stream->current_function != 0) index = find_in_scope (stream, 0, name);
        if (index < 0) index = declare_in_scope (stream, stream->current_function, name);
    }

    return make_variable (index, start);
}

token_t read_symbol (const char* source, int* position) {
    assert (source != NULL);
    assert (position != NULL);

    int start = *position;
    int c = (unsigned char)source[(*position)++];

    switch (c) {
        case '+': return make_operation (OP_ADD,    start);
        case '-': return make_operation (OP_SUB,    start);
        case '*': return make_operation (OP_MUL,    start);
        case '/': return make_operation (OP_DIV,    start);
        case '^': return make_operation (OP_POW,    start);
        case '(': return make_operation (OP_LPAREN, start);
        case ')': return make_operation (OP_RPAREN, start);
        case ';': return make_operation (OP_SEMI,   start);
        case ',': return make_operation (OP_COMMA,  start);
        default:  break;
    }

    lexer_error (source, start);
    return make_eof (start);
}

void tokenize (const char* source, token_stream_t* stream) {
    assert (source != NULL);
    assert (stream != NULL);

    int position = 0;
    skip_whitespace (source, &position);

    while (source[position] != '\0') {
        int marker_len = comment_marker_length (source, position);

        if (marker_len > 0) {
            position += marker_len;
            while (source[position] != '\0' && source[position] != '\n') position++;
            skip_whitespace (source, &position);
            continue;
        }

        int c = (unsigned char)source[position];
        token_t tok;

        if      (isdigit (c))  tok = read_number   (source, &position);
        else if (isalpha (c))  tok = read_variable (source, &position, stream);
        else                   tok = read_symbol   (source, &position);

        token_stream_push (stream, tok);
        skip_whitespace (source, &position);
    }

    token_stream_push (stream, make_eof (position));
}

const char* op_name (op_t op) {
    switch (op) {
        case OP_ADD:    return "+";
        case OP_SUB:    return "-";
        case OP_MUL:    return "*";
        case OP_DIV:    return "/";
        case OP_POW:    return "^";
        case OP_ASSIGN: return "plusminus";
        case OP_LPAREN: return "(";
        case OP_RPAREN: return ")";
        case OP_SEMI:   return ";";
        case OP_LBRACE: return "navoz";
        case OP_RBRACE: return "zavoz";
        case OP_EOF:    return "EOF";
        case OP_IF:     return "chem_..._if";
        case OP_ELSE:   return "else";
        case OP_WHILE:  return "kruti_..._baraban";
        case OP_RETURN: return "otvali";
        case OP_MAIN:   return "main";
        case OP_ENDMAIN: return "craft";
        case OP_PRINT:  return "slay";
        case OP_LT:     return "nedosol";
        case OP_GT:     return "peresol";
        case OP_LE:     return "nedosol_ladno";
        case OP_GE:     return "peresol_ladno";
        case OP_EQ:     return "v_samiy_raz";
        case OP_NE:     return "ne_v_tot_posol";
        case OP_KIRDIK: return "kirdik";
        case OP_HVAT:   return "hvat";
        default:        return "?";
    }
}

void token_stream_dump (const token_stream_t* stream, FILE* out) {
    assert (stream != NULL);
    assert (out != NULL);

    for (size_t i = 0; i < stream->size; i++) {
        token_t tok = stream->data[i];

        fprintf (out, "[%zu] ", i);

        switch (tok.type) {
            case TOK_NUM:
                fprintf (out, "NUM %lg\n", tok.value.num);
                break;
            case TOK_VAR:
                fprintf (out, "VAR %s\n", stream->vars[tok.value.var_index].name);
                break;
            case TOK_OP:
                fprintf (out, "OP  %s\n", op_name (tok.value.op));
                break;
            case TOK_EOF:
                fprintf (out, "EOF\n");
                break;
            case TOK_FUNC_DECL:
                fprintf (out, "FUNC %s\n", stream->vars[tok.value.var_index].name);
                break;
            default:
                fprintf (out, "?\n");
        }
    }
}

int comment_marker_length (const char* source, int pos) {
    assert (source != NULL);

    if (strncmp (source + pos, "ne", 2) != 0) return 0;
    int p = pos + 2;

    if (isalnum ((unsigned char)source[p]) || source[p] == '_') return 0;

    while (source[p] == ' ' || source[p] == '\t') p++;

    if (strncmp (source + p, "podglyadivai", 12) != 0) return 0;
    p += 12;

    if (isalnum ((unsigned char)source[p]) || source[p] == '_') return 0;

    return p - pos;
}
