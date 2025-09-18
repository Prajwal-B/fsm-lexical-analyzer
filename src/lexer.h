#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include <stddef.h>

typedef enum {
    // Keywords
    T_KEYWORD_IF, T_KEYWORD_ELSE, T_KEYWORD_WHILE, T_KEYWORD_FOR,
    T_KEYWORD_RETURN, T_KEYWORD_INT, T_KEYWORD_FLOAT, T_KEYWORD_CHAR, T_KEYWORD_VOID,
    // Identifier
    T_IDENTIFIER,
    // Literals
    T_INT_LITERAL, T_FLOAT_LITERAL, T_STRING_LITERAL,
    // Operators (representative)
    T_OP_PLUS, T_OP_MINUS, T_OP_MUL, T_OP_DIV, T_OP_ASSIGN,
    T_OP_EQ, T_OP_NEQ, T_OP_LT, T_OP_LTE, T_OP_GT, T_OP_GTE,
    T_OP_INC, T_OP_DEC, T_OP_PLUS_ASSIGN, T_OP_MINUS_ASSIGN,
    T_OP_MUL_ASSIGN, T_OP_DIV_ASSIGN, T_OP_AND, T_OP_OR, T_OP_NOT,
    // Separators
    T_SEPARATOR_LPAREN, T_SEPARATOR_RPAREN, T_SEPARATOR_LBRACE, T_SEPARATOR_RBRACE,
    T_SEPARATOR_LBRACK, T_SEPARATOR_RBRACK, T_SEPARATOR_SEMICOLON, T_SEPARATOR_COMMA,
    // Special
    T_EOF,
    T_UNKNOWN,
    T_ERROR_UNTERMINATED_STRING
} TokenType;

typedef struct {
    TokenType type;
    char *lexeme;   // caller must free
    size_t line;    // line number where lexeme starts (1-based)
    size_t column;  // column number where lexeme starts (1-based)
} Token;

// Lexer API
int lexer_init(FILE *f);   // returns 0 on success
Token lexer_next(void);    // returns next token; caller must free token.lexeme
void lexer_close(void);

// Utility
const char *token_type_to_string(TokenType t);

#endif // LEXER_H