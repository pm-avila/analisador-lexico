#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

static FILE *source_fp = NULL;
static int current_line = 1;
static int current_col = 0;

// Keywords list
static const char *keywords[] = {
    "programa", "inicio", "fim", "inteiro", "flutuante", "se", "entao", "senao", "fimse",
    "para", "de", "ate", "passo", "faca", "fimpara", "enquanto", "fimenquanto",
    "e", "ou", "nao", "leia", "escreva", "escreval", "procedimento", "retorna", "vazio", "div"
};
static const int num_keywords = sizeof(keywords) / sizeof(keywords[0]);

void init_lexer(FILE *fp) {
    source_fp = fp;
    current_line = 1;
    current_col = 0;
}

// Helper to get next char and update position
static int get_char() {
    int c = fgetc(source_fp);
    if (c != EOF) {
        if (c == '\n') {
            current_line++;
            current_col = 0;
        } else {
            current_col++;
        }
    }
    return c;
}

// Helper to put back char and update position
static void unget_char(int c) {
    if (c == EOF) return;
    ungetc(c, source_fp);
    if (c == '\n') {
        current_line--;
        current_col = 0; // approximate, we accept this limitation for now
    } else {
        current_col--;
    }
}

// Helper for standard C99 compatibility
static char *my_strdup(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s) + 1;
    char *new_s = malloc(len);
    if (new_s) memcpy(new_s, s, len);
    return new_s;
}

// Function to create a token
static Token make_token(TokenType type, char *lexeme, int line, int col) {
    Token token;
    token.type = type;
    token.lexeme = lexeme ? my_strdup(lexeme) : my_strdup("");
    token.line = line;
    token.column = col;
    return token;
}

void print_token(Token token) {
    const char *type_str = "UNKNOWN";
    switch (token.type) {
        case TOKEN_KEYWORD: type_str = "KEYWORD"; break;
        case TOKEN_ID: type_str = "ID"; break;
        case TOKEN_INT_LIT: type_str = "INTEGER"; break;
        case TOKEN_FLOAT_LIT: type_str = "FLOAT"; break;
        case TOKEN_STRING_LIT: type_str = "STRING"; break;
        case TOKEN_OPERATOR: type_str = "OPERATOR"; break;
        case TOKEN_DELIMITER: type_str = "DELIMITER"; break;
        case TOKEN_EOF: type_str = "EOF"; break;
        case TOKEN_ERROR: type_str = "ERROR"; break;
    }
    // Format: <Line:Col> [Type] Lexeme
    printf("<%d:%d> [%s] %s\n", token.line, token.column, type_str, token.lexeme);
}

void free_token(Token token) {
    if (token.lexeme) free(token.lexeme);
}

static int is_keyword(const char *str) {
    for (int i = 0; i < num_keywords; i++) {
        if (strcmp(str, keywords[i]) == 0) return 1;
    }
    return 0;
}

Token get_next_token() {
    int c;
    while ((c = get_char()) != EOF) {
        // Skip whitespace
        if (isspace(c)) continue;

        // Track start of token
        int start_line = current_line;
        int start_col = current_col;

        // Comments logic
        if (c == '/') {
            int next = get_char();
            if (next == '/') {
                // Single line comment: read until newline
                while ((c = get_char()) != EOF && c != '\n');
                continue; // Restart loop
            } else if (next == '*') {
                // Multi line comment: read until */
                while (1) {
                    c = get_char();
                    if (c == EOF) {
                        return make_token(TOKEN_ERROR, "Unterminated comment", start_line, start_col);
                    }
                    if (c == '*') {
                        int next_next = get_char();
                        if (next_next == '/') break;
                        unget_char(next_next);
                    }
                }
                continue; // Restart loop
            } else {
                unget_char(next);
                // Not a comment, it's just '/' operator
                return make_token(TOKEN_OPERATOR, "/", start_line, start_col);
            }
        }

        // Identifiers and Keywords
        if (isalpha(c) || c == '_') {
            char buffer[256];
            int i = 0;
            buffer[i++] = c;

            while ((c = get_char()) != EOF) {
                if (isalnum(c) || c == '_') {
                    if (i < 255) buffer[i++] = c;
                } else {
                    unget_char(c);
                    break;
                }
            }
            buffer[i] = '\0';

            if (is_keyword(buffer)) {
                return make_token(TOKEN_KEYWORD, buffer, start_line, start_col);
            } else {
                return make_token(TOKEN_ID, buffer, start_line, start_col);
            }
        }

        // Numbers (Integer and Float)
        if (isdigit(c)) {
            char buffer[256];
            int i = 0;
            buffer[i++] = c;
            int is_float = 0;

            // Read integer part
            while ((c = get_char()) != EOF && isdigit(c)) {
                 if (i < 255) buffer[i++] = c;
            }

            // Check dot
            if (c == '.') {
                is_float = 1;
                if (i < 255) buffer[i++] = c;
                while ((c = get_char()) != EOF && isdigit(c)) {
                     if (i < 255) buffer[i++] = c;
                }
            }

            // Check exponent
            if (c == 'e' || c == 'E') {
                is_float = 1;
                if (i < 255) buffer[i++] = c;

                c = get_char();
                if (c == '+' || c == '-') {
                    if (i < 255) buffer[i++] = c;
                    c = get_char();
                }

                while (c != EOF && isdigit(c)) {
                    if (i < 255) buffer[i++] = c;
                    c = get_char();
                }
            }

            unget_char(c);
            buffer[i] = '\0';
            return make_token(is_float ? TOKEN_FLOAT_LIT : TOKEN_INT_LIT, buffer, start_line, start_col);
        }

        // String Literals
        if (c == '"') {
            char buffer[1024];
            int i = 0;
            buffer[i++] = c; // Include opening quote

            while (1) {
                c = get_char();
                if (c == EOF) {
                    return make_token(TOKEN_ERROR, "Unclosed string literal", start_line, start_col);
                }

                if (i < 1023) buffer[i++] = c;

                if (c == '\\') {
                    // Escape character, read next
                    int next = get_char();
                    if (next != EOF) {
                        if (i < 1023) buffer[i++] = next;
                    }
                } else if (c == '"') {
                    break;
                } else if (c == '\n') {
                    // Assuming strings cannot span lines
                     unget_char(c);
                     // We should probably consume the newline to avoid infinite loops if the caller doesn't handle ERROR
                     // But the requirement says "Detect unclosed strings ... with location data".
                     // If we return error, we assume the caller handles it.
                     // But if we unget newline, next call will see newline, skip it, and then what?
                     // We need to return the token as is.
                     buffer[i] = '\0';
                     return make_token(TOKEN_ERROR, "Unclosed string literal (newline)", start_line, start_col);
                }
            }
            buffer[i] = '\0';
            return make_token(TOKEN_STRING_LIT, buffer, start_line, start_col);
        }

        // Operators & Delimiters
        // Check for multi-char operators first: ==, !=, <=, >=, &&, ||

        // =, ==
        if (c == '=') {
            int next = get_char();
            if (next == '=') {
                return make_token(TOKEN_OPERATOR, "==", start_line, start_col);
            }
            unget_char(next);
            return make_token(TOKEN_OPERATOR, "=", start_line, start_col);
        }

        // <, <=
        if (c == '<') {
            int next = get_char();
            if (next == '=') {
                return make_token(TOKEN_OPERATOR, "<=", start_line, start_col);
            }
            unget_char(next);
            return make_token(TOKEN_OPERATOR, "<", start_line, start_col);
        }

        // >, >=
        if (c == '>') {
            int next = get_char();
            if (next == '=') {
                return make_token(TOKEN_OPERATOR, ">=", start_line, start_col);
            }
            unget_char(next);
            return make_token(TOKEN_OPERATOR, ">", start_line, start_col);
        }

        // !, !=
        if (c == '!') {
            int next = get_char();
            if (next == '=') {
                return make_token(TOKEN_OPERATOR, "!=", start_line, start_col);
            }
            unget_char(next);
            // '!' is not a single char operator
            char err[2] = {c, '\0'};
            return make_token(TOKEN_ERROR, err, start_line, start_col);
        }

        // &&
        if (c == '&') {
            int next = get_char();
            if (next == '&') {
                return make_token(TOKEN_OPERATOR, "&&", start_line, start_col);
            }
            unget_char(next);
            return make_token(TOKEN_ERROR, "&", start_line, start_col);
        }

        // ||
        if (c == '|') {
            int next = get_char();
            if (next == '|') {
                return make_token(TOKEN_OPERATOR, "||", start_line, start_col);
            }
            unget_char(next);
            return make_token(TOKEN_ERROR, "|", start_line, start_col);
        }

        // Single char operators: +, -, *, /, %
        if (strchr("+-*%", c)) {
            char op[2] = {c, '\0'};
            return make_token(TOKEN_OPERATOR, op, start_line, start_col);
        }

        // Delimiters: (, ), [, ], {, }, ,, ;, :
        if (strchr("()[]{};,:", c)) {
            char del[2] = {c, '\0'};
            return make_token(TOKEN_DELIMITER, del, start_line, start_col);
        }

        // Unknown character
        char err[2] = {c, '\0'};
        return make_token(TOKEN_ERROR, err, start_line, start_col);
    }

    return make_token(TOKEN_EOF, "EOF", current_line, current_col);
}
