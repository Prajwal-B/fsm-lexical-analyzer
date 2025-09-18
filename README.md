# DFA-Based Lexical Analyzer

A complete C implementation of a lexical analyzer for a C-like language using deterministic finite automata (DFA) without external dependencies.

## Features

- **Pure C implementation** - No lex/flex/yacc/ANTLR dependencies
- **DFA-driven scanning** - Efficient character class-based state machine
- **Longest-match tokenization** - Proper handling of multi-character operators
- **Complete C-like language support** - Keywords, identifiers, literals, operators, separators
- **Robust error handling** - Graceful handling of unterminated strings and unknown tokens
- **Flexible output formats** - Human-readable and JSON output modes
- **Comprehensive testing** - Automated test suite with expected outputs

## Building

### Requirements
- GCC with C11 support
- Standard Linux environment
- No external libraries required

### Compilation
```bash
make
```

This compiles with: `gcc -std=c11 -Wall -Wextra -O2`

## Usage

```bash
# Human-readable output (default)
./lexer source.c

# JSON output
./lexer -j source.c
```

### Output Formats

**Human-readable (default):**
```
[Line: 1, Col: 1] T_KEYWORD_INT    "int"
[Line: 1, Col: 5] T_IDENTIFIER     "main"
[Line: 1, Col: 9] T_SEPARATOR_LPAREN    "("
```

**JSON format (-j flag):**
```json
[
  {
    "type": "T_KEYWORD_INT",
    "lexeme": "int",
    "line": 1,
    "column": 1
  }
]
```

## Language Support

### Keywords
`if`, `else`, `while`, `for`, `return`, `int`, `float`, `char`, `void`

### Identifiers
Pattern: `[A-Za-z_][A-Za-z0-9_]*`

### Literals

**Integer literals:** `[0-9]+`
- Example: `123`, `0`, `999`

**Float literals:** Support multiple formats
- `123.456` - standard decimal
- `123.` - trailing decimal point
- `.456` - leading decimal point
- `1.23e-4`, `2.5E+10` - scientific notation

**String literals:** `"..."` with escape sequences
- Supported escapes: `\n`, `\t`, `\"`, `\\`, `\r`, `\0`
- Example: `"Hello\nWorld\"Test\""`

### Operators

**Arithmetic:** `+`, `-`, `*`, `/`, `=`
**Comparison:** `==`, `!=`, `<`, `<=`, `>`, `>=`
**Increment/Decrement:** `++`, `--`
**Assignment:** `+=`, `-=`, `*=`, `/=`
**Logical:** `&&`, `||`, `!`

### Separators
`(`, `)`, `{`, `}`, `[`, `]`, `;`, `,`

### Comments
- Single-line: `// comment to end of line`
- Multi-line: `/* comment spanning multiple lines */`

## Testing

```bash
# Run all tests
make test

# Clean build artifacts
make clean

# Rebuild everything
make rebuild
```

The test suite compares lexer output against expected "gold" files using `diff -u`.

## Implementation Details

### DFA Design

The lexer uses a character class-based DFA with the following classes:
- `LETTER` (A-Za-z_)
- `DIGIT` (0-9)  
- `DOT` (.)
- `QUOTE` (")
- `SLASH` (/)
- `STAR` (*)
- Operator characters (`=`, `!`, `<`, `>`, `+`, `-`, `&`, `|`)
- `WHITESPACE` (space, tab, \r)
- `NEWLINE` (\n)
- `SEPARATOR` (;,(){}[])
- `OTHER` (everything else)
- `EOF` (end of input)

### Longest-Match Implementation

The scanner implements maximal munch by:
1. Continuing state transitions as long as possible
2. Tracking the last accepting state and position
3. Backtracking to the longest accepting match when no more transitions are possible
4. Using priority rules when match lengths are equal

### Priority Rules

When multiple token types could match the same lexeme:
1. String literal > Float literal > Integer literal > Identifier/Keyword
2. Multi-character operators > Single-character operators  
3. Keywords are recognized by identifier lookup after scanning

### Memory Management

- Input files are read entirely into memory for simplified backtracking
- All token lexemes are dynamically allocated - caller must `free()`
- Clean separation between lexer core and I/O operations

## Diagrams

Generate DFA visualizations:

```bash
# Number literal DFA
dot -Tpng diagrams/number.dot -o diagrams/number.png

# Operator DFA  
dot -Tpng diagrams/operator.dot -o diagrams/operator.png
```

## Example Usage

```bash
# Build the lexer
make

# Run tests to verify correctness
make test

# Analyze a source file with JSON output
./lexer -j tests/example1.c
```

## File Structure

```
├── src/
│   ├── lexer.h          # Public API and token definitions
│   ├── lexer.c          # Core DFA implementation
│   └── main.c           # Command-line driver program
├── tests/
│   ├── example1.c       # Comprehensive test input
│   └── example1.gold    # Expected output for example1.c
├── diagrams/
│   ├── number.dot       # Number literal DFA visualization
│   └── operator.dot     # Operator DFA visualization
├── Makefile             # Build system
└── README.md            # This file
```

## Error Handling

- **Unterminated strings:** Produce `T_ERROR_UNTERMINATED_STRING` token
- **Unknown characters:** Produce `T_UNKNOWN` token and continue scanning
- **File I/O errors:** Return non-zero exit code with error message
- **Memory allocation failures:** Graceful degradation where possible

## Standards Compliance

- **C11 standard** - Uses only standard library functions
- **Portable code** - Works on standard Linux environments
- **Warning-free compilation** - Compiles cleanly with `-Wall -Wextra`
- **No external dependencies** - Self-contained implementation