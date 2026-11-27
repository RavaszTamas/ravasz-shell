#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFSIZE 64
#define TOKEN_DELIM "\t\n\r\a "

typedef enum {
    Q_none, Q_single, Q_double, Q_backlash // basic case, inside single quotes, double quotes
} quote_t;

typedef struct tokenizer {
    int argc; // number of arguments
    quote_t quote;
} tokenizer_t;

// the tokens array
// size of the tokens array
// capacity of the tokens array
// new token string
// length of new token string
void save_token(char **tokens, size_t *n, size_t *cap, const char *s, size_t len) {
    if (*n + 1 >= *cap) {
        *cap += BUFSIZE;
        *tokens = realloc(*tokens, sizeof(char *) * *cap);
        if (*tokens == NULL) {
            perror("realloc error");
            exit(EXIT_FAILURE);
        }
    }

    char *arg = malloc(sizeof(char) * (len + 1));

    if (arg == NULL) {
        perror("malloc error");
        exit(EXIT_FAILURE);
    }

    memcpy(arg, s, len);

    arg[len] = '\0'; // end of string

    tokens[(*n)++] = arg;
}


char **rsh_parse_input_state(char *line) {
    size_t cap = BUFSIZE;
    size_t position = 0;
    char *ptr; // current pointer in the line
    char **tokens = malloc(sizeof(char *) * cap); // total amount of tokens
    char *word_buffer = malloc(sizeof(char) * strlen(line)); // buffer in which we are saving the word

    if (tokens == NULL || word_buffer == NULL) {
        perror("malloc error");
        exit(EXIT_FAILURE);
    }

    // pointer to current character
    size_t wsize = 0;
    quote_t state = Q_none;

    bool keep = false; // we need to discard ''

    const char *DELIMITER = "\n \t";

    for (;;) {
        ptr = line++;

        switch (*ptr) {
            case '\0': // end of the buffer
                switch (state) {
                    case Q_none:
                        if (wsize > 0 || keep) {
                            save_token(tokens, &position, &cap, word_buffer, wsize);
                        }
                        break;
                    case Q_single:
                    case Q_backlash:
                    case Q_double:
                        perror("unterminated quote/backlash");
                        free(word_buffer);
                        for (int i = 0; tokens[i] != NULL; i++) free(tokens[i]);
                        free(tokens);
                        return NULL;
                    default:


                }
                break;
            case '\\':
                switch (state) {
                    case Q_none:
                        state = Q_backlash;
                        break;
                    case Q_single:
                        word_buffer[wsize++] = *ptr;
                        break;
                    case Q_double:
                        break;
                    case Q_backlash:
                        word_buffer[wsize++] = *ptr;
                        state = Q_none;
                        break;
                }
                break;
            case '\"':
                switch (state) {
                    case Q_none:
                        state = Q_double;
                        break;
                    case Q_single:
                        word_buffer[wsize++] = *ptr;
                        break;
                    case Q_double:
                        state = Q_none;
                        break;
                    case Q_backlash:
                        word_buffer[wsize++] = *ptr;
                        state = Q_none;
                        break;
                    default:
                        perror("invalid state");
                        exit(EXIT_FAILURE);
                }
                break;
            case '\'':
                switch (state) {
                    case Q_none:
                        state = Q_single;
                        break;
                    case Q_single:
                        state = Q_none;
                        break;
                    case Q_double:
                        word_buffer[wsize++] = *ptr;
                        break;
                    case Q_backlash:
                        word_buffer[wsize++] = *ptr;
                        state=Q_none;
                        break;
                    default:
                        perror("invalid state");
                        exit(EXIT_FAILURE);
                }
                break;
            default:
                switch (state) {
                    case Q_none:
                        if (strchr(DELIMITER, *ptr) != NULL) {
                            // check if the current pointer points to any delimiter
                            if (wsize > 0 || keep) {
                                save_token(tokens, &position, &cap, word_buffer, wsize);
                            }
                            wsize = 0;
                            keep = false;
                        } else {
                            word_buffer[wsize++] = *ptr;
                        }
                        break;
                    case Q_double:
                    case Q_single:
                        word_buffer[wsize++] = *ptr;
                        break;
                    case Q_backlash:
                        word_buffer[wsize++] = *ptr;
                        state = Q_none;
                        break;
                    default:
                        perror("invalid state");
                        exit(EXIT_FAILURE);

                }
                break;
        }

        if (*ptr == '\0') {
            break;
        }
    }

    free(word_buffer);
    tokens[position] = NULL;

    return tokens;
}
