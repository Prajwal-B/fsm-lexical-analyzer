/* Test file for lexical analyzer
 * Tests: keywords, identifiers, literals, operators, comments, separators
 */

// Single-line comment test
int main(void) {
    /* Multi-line comment
       spanning multiple lines */
    
    // Keywords and identifiers
    if (x > 0) {
        return 123;
    } else {
        float y = 3.14159;
    }
    
    // Integer and float literals
    int a = 42;
    float b = 123.456;
    float c = .789;
    float d = 456.;
    float e = 1.23e-4;
    float f = 2.5E+10;
    
    // String literals with escapes
    char *str1 = "Hello, World!";
    char *str2 = "Line 1\nLine 2\t\"Quoted\"";
    char *str3 = "Backslash: \\ Null: \0 Return: \r";
    
    // Operators - test longest match
    x = y;
    x == y;
    x != y;
    x <= y;
    x >= y;
    x++;
    --y;
    x += 5;
    y -= 3;
    z *= 2;
    w /= 4;
    
    // Logical operators
    if (a && b || !c) {
        for (i = 0; i < 10; i++) {
            // do something
        }
    }
    
    // Separators and brackets
    arr[index] = {1, 2, 3};
    func(param1, param2);
    
    // Tricky operator sequences
    x === y; // should be == then =
    y +++ z; // should be ++ then +
    
    // Edge case: unterminated string at end
    char *bad = "unterminated