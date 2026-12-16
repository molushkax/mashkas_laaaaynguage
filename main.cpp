#include "frontend/include/tokens.h"
#include "frontend/include/parser.h"
#include "frontend/include/ast.h"

//TODO на завтра)
//TODO вывод print ну и название придумать
//TODO main ... craft
//TODO норм расписать грамматику
//TODO трига
//TODO фул бэкэнд)...
//TODO квадратку
//TODO рекурсию, фибоначчи на ней ваще хз скок займет
//TODO readme maybe docs
//TODO middle если вдруг остальное успею...

int main () {
    FILE* in = fopen ("data/code.txt", "r");
    if (in == NULL) {
        printf ("Cannot open data/code.txt\n");
        return 1;
    }

    fseek (in, 0, SEEK_END);
    size_t file_size = ftell (in);
    fseek (in, 0, SEEK_SET);

    char* source = (char*)calloc (file_size + 1, sizeof (char));
    if (source == NULL) {
        printf ("Error with memory allocation\n");
        fclose (in);
        return 1;
    }

    size_t read_bytes = fread (source, 1, file_size, in);
    source[read_bytes] = '\0';
    fclose (in);

    token_stream_t stream = {};
    token_stream_init (&stream);
    tokenize (source, &stream);

    printf ("--- TOKENS ---\n");
    token_stream_dump (&stream, stdout);

    stream.pos = 0;
    ast_node_t* root = parse_program (&stream);

    ast_dump_dot (root, &stream, "data/ast.dot");

    ast_free (root);
    token_stream_free (&stream);
    free (source);

    return 0;
}
