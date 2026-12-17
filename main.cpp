#include "frontend/include/tokens.h"
#include "frontend/include/parser.h"
#include "frontend/include/ast.h"
#include "middlend/include/optimize.h"
#include "backend/include/codegen.h"

//TODO все еще на завтра)
//TODO трига
//TODO комментарии
//TODO рекурсию, фибоначчи на ней ваще хз скок займет
//TODO readme maybe docs
//TODO middle если вдруг остальное успею...

int main () {
    char* source_text = read_whole_file ("data/code4.txt");
    if (source_text == NULL) {
        fprintf (stderr, "ERROR: file not found\n");
        return 1;
    }

    token_stream_t token_stream = {};
    token_stream_init (&token_stream);
    tokenize (source_text, &token_stream);

    ast_node_t* program_root = parse_program (&token_stream);
    if (program_root == NULL) {
        fprintf (stderr, "ERROR: parse failed\n");
        token_stream_free (&token_stream);
        free (source_text);
        return 1;
    }

    ast_dump_dot (program_root, &token_stream, "data/ast.dot");

    program_root = optimize (program_root);

    ast_dump_dot (program_root, &token_stream, "data/ast_optimize.dot");

    const char* output_path = "data/code.asm";

    int codegen_result = generate_program (program_root, &token_stream, output_path);
    if (codegen_result != 0) {
        fprintf (stderr, "ERROR: codegen failed\n");
        ast_free (program_root);
        token_stream_free (&token_stream);
        free (source_text);
        return 1;
    }

    printf ("Generated %s\n", output_path);

    ast_free (program_root);
    token_stream_free (&token_stream);
    free (source_text);

    return 0;
}
