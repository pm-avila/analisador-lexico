#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"

int main(int argc, char *argv[]) {
    FILE *fp = stdin;

    if (argc > 1) {
        fp = fopen(argv[1], "r");
        if (!fp) {
            fprintf(stderr, "Error: Could not open file %s\n", argv[1]);
            return 1;
        }
    }

    init_lexer(fp);

    Token token;
    do {
        token = get_next_token();
        print_token(token);
        // We do not stop on error, lexer handles it by returning TOKEN_ERROR
        // But main loop continues until EOF
        if (token.type == TOKEN_EOF) {
            free_token(token);
            break;
        }
        free_token(token);
    } while (1);

    if (fp != stdin) {
        fclose(fp);
    }

    return 0;
}
