/* src/lexer.c - DFA-based lexical analyzer for C-like language
 * Implements longest-match scanning with priority-based resolution
 * Build: gcc -std=c11 -Wall -Wextra -O2 -c lexer.c
 */

#include "lexer.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

// Character classes for compact DFA table
typedef enum {
    CC_LETTER,      // A-Za-z_
    CC_DIGIT,       // 0-9
    CC_DOT,         // .
    CC_QUOTE,       // "
    CC_SLASH,       // /
    CC_STAR,        // *
    CC_EQUALS,      // =
    CC_BANG,        // !
    CC_LT,          // <
    CC_GT,          // >
    CC_PLUS,        // +
    CC_MINUS,       // -
    CC_AMPERSAND,   // &
    CC_PIPE,        // |
    CC_WHITESPACE,  // space, tab, \r
    CC_NEWLINE,     // \n
    CC_SEPARATOR,   // ; , ( ) { } [ ]
    CC_OTHER,       // everything else
    CC_EOF,         // end of file
    CC_COUNT
} CharClass;

// DFA states
typedef enum {
    S_START,
    S_IDENTIFIER,
    S_NUMBER,
    S_NUMBER_DOT,
    S_FLOAT,
    S_FLOAT_EXP,
    S_FLOAT_EXP_SIGN,
    S_FLOAT_EXP_DIGITS,
    S_STRING,
    S_STRING_ESCAPE,
    S_SLASH,
    S_COMMENT_SINGLE,
    S_COMMENT_MULTI,
    S_COMMENT_MULTI_STAR,
    S_EQUALS,
    S_BANG,
    S_LT,
    S_GT,
    S_PLUS,
    S_MINUS,
    S_AMPERSAND,
    S_PIPE,
    S_DEAD
} State;

// Global lexer state
static char *input_buffer = NULL;
static size_t input_size = 0;
static size_t pos = 0;
static size_t line = 1;
static size_t column = 1;

// Keywords lookup table
static const struct {
    const char *word;
    TokenType type;
} keywords[] = {
    {"if", T_KEYWORD_IF},
    {"else", T_KEYWORD_ELSE},
    {"while", T_KEYWORD_WHILE},
    {"for", T_KEYWORD_FOR},
    {"return", T_KEYWORD_RETURN},
    {"int", T_KEYWORD_INT},
    {"float", T_KEYWORD_FLOAT},
    {"char", T_KEYWORD_CHAR},
    {"void", T_KEYWORD_VOID}
};

static CharClass char_to_class(char c) {
    if (c == 0) return CC_EOF;
    if (isalpha(c) || c == '_') return CC_LETTER;
    if (isdigit(c)) return CC_DIGIT;
    if (c == '.') return CC_DOT;
    if (c == '"') return CC_QUOTE;
    if (c == '/') return CC_SLASH;
    if (c == '*') return CC_STAR;
    if (c == '=') return CC_EQUALS;
    if (c == '!') return CC_BANG;
    if (c == '<') return CC_LT;
    if (c == '>') return CC_GT;
    if (c == '+') return CC_PLUS;
    if (c == '-') return CC_MINUS;
    if (c == '&') return CC_AMPERSAND;
    if (c == '|') return CC_PIPE;
    if (c == '\n') return CC_NEWLINE;
    if (c == ' ' || c == '\t' || c == '\r') return CC_WHITESPACE;
    if (c == ';' || c == ',' || c == '(' || c == ')' || 
        c == '{' || c == '}' || c == '[' || c == ']') return CC_SEPARATOR;
    return CC_OTHER;
}

static char peek_char(void) {
    return (pos < input_size) ? input_buffer[pos] : 0;
}

static char next_char(void) {
    if (pos >= input_size) return 0;
    char c = input_buffer[pos++];
    if (c == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    return c;
}

static void backup_pos(size_t backup_pos, size_t backup_line, size_t backup_col) {
    pos = backup_pos;
    line = backup_line;
    column = backup_col;
}

static TokenType lookup_keyword(const char *lexeme) {
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
        if (strcmp(lexeme, keywords[i].word) == 0) {
            return keywords[i].type;
        }
    }
    return T_IDENTIFIER;
}

static char *make_lexeme(size_t start_pos, size_t end_pos) {
    size_t len = end_pos - start_pos;
    char *lexeme = malloc(len + 1);
    if (!lexeme) return NULL;
    memcpy(lexeme, input_buffer + start_pos, len);
    lexeme[len] = '\0';
    return lexeme;
}

static Token make_token(TokenType type, size_t start_pos, size_t end_pos, 
                       size_t token_line, size_t token_column) {
    Token token = {0};
    token.type = type;
    token.lexeme = make_lexeme(start_pos, end_pos);
    token.line = token_line;
    token.column = token_column;
    return token;
}

static Token scan_identifier(size_t start_pos, size_t start_line, size_t start_col) {
    while (true) {
        CharClass cc = char_to_class(peek_char());
        if (cc != CC_LETTER && cc != CC_DIGIT) break;
        next_char();
    }
    
    char *lexeme = make_lexeme(start_pos, pos);
    TokenType type = lookup_keyword(lexeme);
    
    Token token = {type, lexeme, start_line, start_col};
    return token;
}

static Token scan_number(size_t start_pos, size_t start_line, size_t start_col) {
    bool is_float = false;
    
    // Consume initial digits
    while (char_to_class(peek_char()) == CC_DIGIT) {
        next_char();
    }
    
    // Check for decimal point
    if (char_to_class(peek_char()) == CC_DOT) {
        next_char();
        is_float = true;
        
        // Consume fractional digits (optional)
        while (char_to_class(peek_char()) == CC_DIGIT) {
            next_char();
        }
    }
    
    // Check for exponent
    char c = peek_char();
    if (c == 'e' || c == 'E') {
        next_char();
        is_float = true;
        
        // Optional sign
        c = peek_char();
        if (c == '+' || c == '-') {
            next_char();
        }
        
        // Required exponent digits
        if (char_to_class(peek_char()) != CC_DIGIT) {
            // Invalid exponent, backtrack
            backup_pos(start_pos, start_line, start_col);
            while (char_to_class(peek_char()) == CC_DIGIT) {
                next_char();
            }
            is_float = false;
        } else {
            while (char_to_class(peek_char()) == CC_DIGIT) {
                next_char();
            }
        }
    }
    
    TokenType type = is_float ? T_FLOAT_LITERAL : T_INT_LITERAL;
    return make_token(type, start_pos, pos, start_line, start_col);
}

static Token scan_float_starting_dot(size_t start_pos, size_t start_line, size_t start_col) {
    next_char(); // consume the dot
    
    // Must have at least one digit after dot
    if (char_to_class(peek_char()) != CC_DIGIT) {
        // Not a float, just a dot - treat as unknown
        return make_token(T_UNKNOWN, start_pos, pos, start_line, start_col);
    }
    
    // Consume fractional digits
    while (char_to_class(peek_char()) == CC_DIGIT) {
        next_char();
    }
    
    // Optional exponent
    char c = peek_char();
    if (c == 'e' || c == 'E') {
        next_char();
        
        // Optional sign
        c = peek_char();
        if (c == '+' || c == '-') {
            next_char();
        }
        
        // Consume exponent digits
        while (char_to_class(peek_char()) == CC_DIGIT) {
            next_char();
        }
    }
    
    return make_token(T_FLOAT_LITERAL, start_pos, pos, start_line, start_col);
}

static Token scan_string(size_t start_pos, size_t start_line, size_t start_col) {
    next_char(); // consume opening quote
    
    while (true) {
        char c = peek_char();
        if (c == 0) {
            // Unterminated string
            return make_token(T_ERROR_UNTERMINATED_STRING, start_pos, pos, start_line, start_col);
        }
        if (c == '"') {
            next_char(); // consume closing quote
            break;
        }
        if (c == '\\') {
            next_char(); // consume backslash
            char escaped = peek_char();
            if (escaped != 0) {
                next_char(); // consume escaped character
            }
        } else {
            next_char();
        }
    }
    
    return make_token(T_STRING_LITERAL, start_pos, pos, start_line, start_col);
}

static void skip_single_comment(void) {
    while (true) {
        char c = peek_char();
        if (c == 0 || c == '\n') break;
        next_char();
    }
}

static void skip_multi_comment(void) {
    while (true) {
        char c = next_char();
        if (c == 0) break;
        if (c == '*' && peek_char() == '/') {
            next_char(); // consume the '/'
            break;
        }
    }
}

static void skip_whitespace(void) {
    while (true) {
        CharClass cc = char_to_class(peek_char());
        if (cc != CC_WHITESPACE && cc != CC_NEWLINE) break;
        next_char();
    }
}

static TokenType separator_token(char c) {
    switch (c) {
        case '(': return T_SEPARATOR_LPAREN;
        case ')': return T_SEPARATOR_RPAREN;
        case '{': return T_SEPARATOR_LBRACE;
        case '}': return T_SEPARATOR_RBRACE;
        case '[': return T_SEPARATOR_LBRACK;
        case ']': return T_SEPARATOR_RBRACK;
        case ';': return T_SEPARATOR_SEMICOLON;
        case ',': return T_SEPARATOR_COMMA;
        default: return T_UNKNOWN;
    }
}

int lexer_init(FILE *f) {
    // Read entire file into memory
    if (fseek(f, 0, SEEK_END) != 0) return -1;
    long file_size = ftell(f);
    if (file_size < 0) return -1;
    if (fseek(f, 0, SEEK_SET) != 0) return -1;
    
    input_size = (size_t)file_size;
    input_buffer = malloc(input_size + 1);
    if (!input_buffer) return -1;
    
    size_t bytes_read = fread(input_buffer, 1, input_size, f);
    input_buffer[bytes_read] = '\0';
    input_size = bytes_read;
    
    pos = 0;
    line = 1;
    column = 1;
    
    return 0;
}

Token lexer_next(void) {
    while (true) {
        skip_whitespace();
        
        size_t start_pos = pos;
        size_t start_line = line;
        size_t start_col = column;
        
        char c = peek_char();
        if (c == 0) {
            return make_token(T_EOF, start_pos, pos, start_line, start_col);
        }
        
        CharClass cc = char_to_class(c);
        
        switch (cc) {
            case CC_LETTER:
                return scan_identifier(start_pos, start_line, start_col);
                
            case CC_DIGIT:
                return scan_number(start_pos, start_line, start_col);
                
            case CC_DOT:
                return scan_float_starting_dot(start_pos, start_line, start_col);
                
            case CC_QUOTE:
                return scan_string(start_pos, start_line, start_col);
                
            case CC_SLASH:
                next_char();
                if (peek_char() == '/') {
                    next_char();
                    skip_single_comment();
                    continue; // Skip whitespace and try again
                } else if (peek_char() == '*') {
                    next_char();
                    skip_multi_comment();
                    continue; // Skip whitespace and try again
                } else if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_DIV_ASSIGN, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_DIV, start_pos, pos, start_line, start_col);
                }
                
            case CC_EQUALS:
                next_char();
                if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_EQ, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_ASSIGN, start_pos, pos, start_line, start_col);
                }
                
            case CC_BANG:
                next_char();
                if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_NEQ, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_NOT, start_pos, pos, start_line, start_col);
                }
                
            case CC_LT:
                next_char();
                if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_LTE, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_LT, start_pos, pos, start_line, start_col);
                }
                
            case CC_GT:
                next_char();
                if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_GTE, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_GT, start_pos, pos, start_line, start_col);
                }
                
            case CC_PLUS:
                next_char();
                if (peek_char() == '+') {
                    next_char();
                    return make_token(T_OP_INC, start_pos, pos, start_line, start_col);
                } else if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_PLUS_ASSIGN, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_PLUS, start_pos, pos, start_line, start_col);
                }
                
            case CC_MINUS:
                next_char();
                if (peek_char() == '-') {
                    next_char();
                    return make_token(T_OP_DEC, start_pos, pos, start_line, start_col);
                } else if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_MINUS_ASSIGN, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_MINUS, start_pos, pos, start_line, start_col);
                }
                
            case CC_STAR:
                next_char();
                if (peek_char() == '=') {
                    next_char();
                    return make_token(T_OP_MUL_ASSIGN, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_OP_MUL, start_pos, pos, start_line, start_col);
                }
                
            case CC_AMPERSAND:
                next_char();
                if (peek_char() == '&') {
                    next_char();
                    return make_token(T_OP_AND, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_UNKNOWN, start_pos, pos, start_line, start_col);
                }
                
            case CC_PIPE:
                next_char();
                if (peek_char() == '|') {
                    next_char();
                    return make_token(T_OP_OR, start_pos, pos, start_line, start_col);
                } else {
                    return make_token(T_UNKNOWN, start_pos, pos, start_line, start_col);
                }
                
            case CC_SEPARATOR:
                next_char();
                return make_token(separator_token(c), start_pos, pos, start_line, start_col);
                
            default:
                next_char();
                return make_token(T_UNKNOWN, start_pos, pos, start_line, start_col);
        }
    }
}

void lexer_close(void) {
    free(input_buffer);
    input_buffer = NULL;
    input_size = 0;
    pos = 0;
    line = 1;
    column = 1;
}

const char *token_type_to_string(TokenType t) {
    switch (t) {
        case T_KEYWORD_IF: return "T_KEYWORD_IF";
        case T_KEYWORD_ELSE: return "T_KEYWORD_ELSE";
        case T_KEYWORD_WHILE: return "T_KEYWORD_WHILE";
        case T_KEYWORD_FOR: return "T_KEYWORD_FOR";
        case T_KEYWORD_RETURN: return "T_KEYWORD_RETURN";
        case T_KEYWORD_INT: return "T_KEYWORD_INT";
        case T_KEYWORD_FLOAT: return "T_KEYWORD_FLOAT";
        case T_KEYWORD_CHAR: return "T_KEYWORD_CHAR";
        case T_KEYWORD_VOID: return "T_KEYWORD_VOID";
        case T_IDENTIFIER: return "T_IDENTIFIER";
        case T_INT_LITERAL: return "T_INT_LITERAL";
        case T_FLOAT_LITERAL: return "T_FLOAT_LITERAL";
        case T_STRING_LITERAL: return "T_STRING_LITERAL";
        case T_OP_PLUS: return "T_OP_PLUS";
        case T_OP_MINUS: return "T_OP_MINUS";
        case T_OP_MUL: return "T_OP_MUL";
        case T_OP_DIV: return "T_OP_DIV";
        case T_OP_ASSIGN: return "T_OP_ASSIGN";
        case T_OP_EQ: return "T_OP_EQ";
        case T_OP_NEQ: return "T_OP_NEQ";
        case T_OP_LT: return "T_OP_LT";
        case T_OP_LTE: return "T_OP_LTE";
        case T_OP_GT: return "T_OP_GT";
        case T_OP_GTE: return "T_OP_GTE";
        case T_OP_INC: return "T_OP_INC";
        case T_OP_DEC: return "T_OP_DEC";
        case T_OP_PLUS_ASSIGN: return "T_OP_PLUS_ASSIGN";
        case T_OP_MINUS_ASSIGN: return "T_OP_MINUS_ASSIGN";
        case T_OP_MUL_ASSIGN: return "T_OP_MUL_ASSIGN";
        case T_OP_DIV_ASSIGN: return "T_OP_DIV_ASSIGN";
        case T_OP_AND: return "T_OP_AND";
        case T_OP_OR: return "T_OP_OR";
        case T_OP_NOT: return "T_OP_NOT";
        case T_SEPARATOR_LPAREN: return "T_SEPARATOR_LPAREN";
        case T_SEPARATOR_RPAREN: return "T_SEPARATOR_RPAREN";
        case T_SEPARATOR_LBRACE: return "T_SEPARATOR_LBRACE";
        case T_SEPARATOR_RBRACE: return "T_SEPARATOR_RBRACE";
        case T_SEPARATOR_LBRACK: return "T_SEPARATOR_LBRACK";
        case T_SEPARATOR_RBRACK: return "T_SEPARATOR_RBRACK";
        case T_SEPARATOR_SEMICOLON: return "T_SEPARATOR_SEMICOLON";
        case T_SEPARATOR_COMMA: return "T_SEPARATOR_COMMA";
        case T_EOF: return "T_EOF";
        case T_UNKNOWN: return "T_UNKNOWN";
        case T_ERROR_UNTERMINATED_STRING: return "T_ERROR_UNTERMINATED_STRING";
        default: return "T_INVALID";
    }
}