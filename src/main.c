/* src/main.c - Main driver program for lexical analyzer
 * Usage: ./lexer [-j] <source-file>
 * Build: gcc -std=c11 -Wall -Wextra -O2 main.c lexer.c -o lexer
 */

#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static void print_usage(const char *program_name) {
    fprintf(stderr, "Usage: %s [-j] <source-file>\n", program_name);
    fprintf(stderr, "  -j    Output tokens as JSON array\n");
}

static void print_json_escaped_string(const char *str) {
    putchar('"');
    for (const char *p = str; *p; p++) {
        switch (*p) {
            case '"':  printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\b': printf("\\b"); break;
            case '\f': printf("\\f"); break;
            case '\n': printf("\\n"); break;
            case '\r': printf("\\r"); break;
            case '\t': printf("\\t"); break;
            default:
                if ((unsigned char)*p < 32) {
                    printf("\\u%04x", (unsigned char)*p);
                } else {
                    putchar(*p);
                }
                break;
        }
    }
    putchar('"');
}

static void print_token_json(const Token *token, bool is_first) {
    if (!is_first) {
        printf(",\n");
    }
    
    printf("  {\n");
    printf("    \"type\": \"%s\",\n", token_type_to_string(token->type));
    printf("    \"lexeme\": ");
    print_json_escaped_string(token->lexeme);
    printf(",\n");
    printf("    \"line\": %zu,\n", token->line);
    printf("    \"column\": %zu\n", token->column);
    printf("  }");
}

static void print_token_human(const Token *token) {
    printf("[Line: %zu, Col: %zu] %s\t\"", 
           token->line, token->column, token_type_to_string(token->type));
    
    // Print lexeme with visible escape sequences for human readability
    for (const char *p = token->lexeme; *p; p++) {
        switch (*p) {
            case '\n': printf("\\n"); break;
            case '\t': printf("\\t"); break;
            case '\r': printf("\\r"); break;
            case '\0': printf("\\0"); break;
            case '\\': printf("\\\\"); break;
            case '"':  printf("\\\""); break;
            default:
                if ((unsigned char)*p < 32 || (unsigned char)*p > 126) {
                    printf("\\x%02x", (unsigned char)*p);
                } else {
                    putchar(*p);
                }
                break;
        }
    }
    printf("\"\n");
}

int main(int argc, char *argv[]) {
    bool json_output = false;
    const char *filename = NULL;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-j") == 0) {
            json_output = true;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        } else if (filename == NULL) {
            filename = argv[i];
        } else {
            fprintf(stderr, "Multiple input files specified\n");
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (filename == NULL) {
        fprintf(stderr, "No input file specified\n");
        print_usage(argv[0]);
        return 1;
    }
    
    // Open input file
    FILE *input_file = fopen(filename, "r");
    if (input_file == NULL) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", filename);
        return 1;
    }
    
    // Initialize lexer
    if (lexer_init(input_file) != 0) {
        fprintf(stderr, "Error: Failed to initialize lexer\n");
        fclose(input_file);
        return 1;
    }
    
    fclose(input_file); // lexer has read the entire file into memory
    
    // Process tokens
    if (json_output) {
        printf("[\n");
    }
    
    bool is_first_token = true;
    
    while (true) {
        Token token = lexer_next();
        
        if (json_output) {
            print_token_json(&token, is_first_token);
            is_first_token = false;
        } else {
            print_token_human(&token);
        }
        
        bool is_eof = (token.type == T_EOF);
        
        // Free the lexeme memory
        free(token.lexeme);
        
        if (is_eof) {
            break;
        }
    }
    
    if (json_output) {
        printf("\n]\n");
    }
    
    // Clean up
    lexer_close();
    
    return 0;
}