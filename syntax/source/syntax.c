#include "scan.c"
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>

static long tokenCount  = 0;
static int  foundMain   = 0;
static int  lastErrLine = -1;   /* line of the last reported error (one error per line) */

/* ---------- prototypes ---------- */
void getToken(void);
void panic(char syncToken);
static void syntax_error(const char *fmt, ...);
static int  expect(int tok, const char *msg);
static void terminator(void);
static int  open_body(const char *what);
static int  isType(int t);
static void condition(const char *what);
static int  close_cond(const char *msg);
static int  isFmtSpec(int t);
static int  string_lit(void);
static void scan_target(void);

void program(void);
void block(void);
void block_contents(void);
void statement(void);
void line(void);
void variable(void);
void factor(void);
void interpolation(void);
void loop(void);
void conditionals(void);
void error(void);
void main_(void);
void outers(void);
void array(void);
void data_type(void);
void declaration_parameter(void);
void function(void);
void func_decl(void);
void struct_block(void);
void struct_(void);
void lower_declaration(void);
void declaration(void);
void include(void);
void expression(void);
void lower_assignment(void);
void logical_or(void);
void logical_and(void);
void binary_or(void);
void binary_xor(void);
void binary_and(void);
void symmetric_equality_comparison(void);
void assymmetric_equality_comparison(void);
void binary_bitwise(void);
void upper_arithmetic(void);
void lower_arithmetic(void);
void prefix(void);
void postfix(void);
void func_call(void);
void input(void);
void print_stmt(void);
void scan_stmt(void);

int main(void) {
    symbolTableSearch();
    if ((fptr = fopen(fileName, "r")) == NULL) {
        printf("ERROR - no file found\n");
        printf("%s\n", fileName);
        return 1;
    }
    if (!debugVal) {
        printf("ERROR - symbol_table.txt not found\n");
        fptrErr = fopen("../bin/err.txt", "w");
        if (fptrErr) {
            fprintf(fptrErr, "ERROR - unknown file extension found\n");
            fclose(fptrErr);
        }
        fclose(fptr);
        return 1;
    }
    if ((fptrErr2 = fopen("../bin/err.txt", "r")) != NULL) {
        printf("error - unknown token found\n");
        fclose(fptrErr2);
        return 1;
    }
    getToken();      /* load the first lookahead token */
    program();
    fclose(fptr);
    return 0;
}

/* ---------- helpers ---------- */
void getToken(void) {
    int c1, c2;
    if (currToken == -1 && !isFirstToken) return;   /* stay at end of input */

    if (isFirstToken) {
        fseek(fptr, 79, SEEK_SET);
        isFirstToken = 0;
    } else {
        fseek(fptr, 45, SEEK_CUR);
    }

    c1 = fgetc(fptr);
    if (c1 == EOF || c1 == '-') {
        currToken = -1;
    } else {
        currToken = c1 - '0';
        c2 = fgetc(fptr);
        if (c2 != EOF && !isspace(c2)) {
            currToken = currToken * 10 + (c2 - '0');
        }
    }
    tokenCount++;
    printf("Finished reading token %d\n", currToken);
    if (currToken == 4) currentLine++;
}

/* Skip ahead to the sync token, a newline, or end of input (does not consume it). */
void panic(char syncToken) {
    while (currToken != syncToken && currToken != 4 && currToken != -1)
        getToken();
}

/* Print "syntax error: <msg> (line N)", but only the first error on a given line.
   A single mistake often trips several rules; the first message is the real one. */
static void syntax_error(const char *fmt, ...) {
    va_list ap;
    if (lastErrLine == currentLine) return;
    lastErrLine = currentLine;
    printf("syntax error: ");
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf(" (line %d)\n", currentLine);
}

/* Consume tok, or report an error and try to recover at tok.
   Returns 1 if the token was found/recovered, 0 if the caller should give up. */
static int expect(int tok, const char *msg) {
    if (currToken == tok) {
        getToken();
        return 1;
    }
    syntax_error("%s", msg);
    panic(tok);
    if (currToken == tok) {
        getToken();
        return 1;
    }
    return 0;
}

/* A statement must end with a newline (or end of file). Consumes the newline. */
static void terminator(void) {
    if (currToken == 4) {
        getToken();
    } else if (currToken == -1) {
        return;
    } else {
        syntax_error("invalid line terminator");
        panic(4);
        if (currToken == 4) getToken();
    }
}

/* '{' followed by a newline, before a body. */
static int open_body(const char *what) {
    if (!expect(62, "'{' is expected")) return 0;
    if (currToken != 4 && currToken != -1) {
        syntax_error("must enter a newline after '{' before defining %s", what);
        panic(4);
    }
    if (currToken == 4) getToken();
    return 1;
}

static int isType(int t) {
    return (t > 20 && t < 27 && t != 24) || t == 72;
}

/* Expression inside the ( ) of while / if; the '(' is already consumed.
   An empty condition gets its own message and no expression() call. */
static void condition(const char *what) {
    if (currToken == 59) {
        syntax_error("%s condition is empty", what);
    } else {
        expression();
    }
}

/* Close a condition's ')'. Returns 1 if parsing can continue into the body.
   Unlike a plain expect(59), it also stops at '{' so a missing ')' does not
   swallow the opening brace of the body. */
static int close_cond(const char *msg) {
    if (currToken == 59) {
        getToken();
        return 1;
    }
    syntax_error("%s", msg);
    while (currToken != 59 && currToken != 62 && currToken != 4 && currToken != -1)
        getToken();
    if (currToken == 59) {
        getToken();
        return 1;
    }
    return currToken == 62;     /* sitting on '{': the body is still parseable */
}

/* Format specifier tokens produced by the lexer inside strings:
   76 %d   77 %f   78 %s   79 %b   80 %c */
static int isFmtSpec(int t) {
    return t >= 76 && t <= 80;
}

/* String literal: D_QUOTE { text } D_QUOTE.
   Between the quotes the lexer hands over ordinary tokens as text, so anything
   except a closing quote, a newline or end of input is accepted.
   Returns the number of format specifiers found, or -1 if the string is malformed. */
static int string_lit(void) {
    int specs = 0;
    if (currToken != 66) {
        syntax_error("a string in double quotes is expected");
        return -1;
    }
    getToken();
    while (currToken != 66 && currToken != 4 && currToken != -1) {
        if (isFmtSpec(currToken)) specs++;
        getToken();
    }
    if (currToken != 66) {
        syntax_error("unterminated string: closing '\"' is missing");
        return -1;
    }
    getToken();
    return specs;
}

/* ---------- PROGRAM ---------- */
void program(void) {
    while (currToken != -1) {
        long before = tokenCount;
        outers();
        if (tokenCount == before && currToken != -1) getToken();
    }
    if (!foundMain)
        printf("syntax error: program no entry point. please define main\n");
}

/* ---------- BLOCK (called after '{' and its newline) ---------- */
void block(void) {
    block_contents();
    if (currToken == 63) {
        getToken();
    } else {
        syntax_error("'}' is expected to close the block");
        panic(63);
        if (currToken == 63) getToken();
    }
}

void block_contents(void) {
    while (currToken != 63 && currToken != -1) {
        long before = tokenCount;
        statement();
        if (tokenCount == before) getToken();   /* guarantee progress */
    }
}

/* ---------- STATEMENT ---------- */
void statement(void) {
    if (currToken == 14) {              /* while */
        getToken();
        loop();
    } else if (currToken == 12) {       /* if */
        getToken();
        conditionals();
    } else if (currToken == 17) {       /* try */
        getToken();
        error();
    } else if (currToken == 74) {       /* print */
        getToken();
        print_stmt();
    } else if (currToken == 75) {       /* scan */
        getToken();
        scan_stmt();
    } else if (currToken == 4) {        /* blank line */
        getToken();
    } else if (currToken == 29) {       /* return [expr]   (29 = RETURN) */
        getToken();
        if (currToken != 4 && currToken != -1) expression();
        terminator();
    } else if (currToken == 15 || currToken == 16) {   /* continue / break (15, 16) */
        getToken();
        terminator();
    } else {
        line();
    }
}

/* ---------- LINE ---------- */
void line(void) {
    if (currToken == 19) {
        getToken();
        declaration();
    } else if (currToken == 20) {
        getToken();
        if (currToken == 19) getToken();
        declaration();
    } else if (isType(currToken)) {
        declaration();
    } else {                            /* expression statement: x = 1, x++, f(a) ... */
        factor();
        terminator();
    }
}

/* ---------- VARIABLE (suffixes after an identifier: [i]  .member  interpolation) ---------- */
void variable(void) {
    for (;;) {
        if (currToken == 60) {
            getToken();
            expression();
            if (!expect(61, "indexing must close with a ']'")) return;
        } else if (currToken == 2) {
            getToken();
            if (!expect(10, "expected an identifier after '.'")) return;
        } else if (currToken == 70) {
            getToken();
            interpolation();
        } else {
            return;
        }
    }
}

/* ---------- FACTOR ---------- */
void factor(void) {
    expression();
}

/* ---------- INTERPOLATION (after the interpolation token was consumed) ---------- */
void interpolation(void) {
    expect(10, "expected an identifier to interpolate");
}

/* ---------- LOOP (after 'while' consumed) ---------- */
void loop(void) {
    if (!expect(58, "'(' is missing")) return;
    condition("while");
    if (!close_cond("')' is missing")) return;
    if (!open_body("the body of while")) return;
    block();
}

/* ---------- CONDITIONALS (after 'if' consumed) ---------- */
void conditionals(void) {
    if (!expect(58, "'(' is expected for conditional clause")) return;
    condition("if");
    if (!close_cond("')' is expected for conditional clause")) return;
    if (!open_body("a conditional body")) return;
    block();
    if (currToken == 13) {              /* else */
        getToken();
        if (currToken == 12) {          /* else if */
            getToken();
            conditionals();
        } else {
            if (!open_body("an else body")) return;
            block();
        }
    }
}

/* ---------- PRINT (after 'print' consumed): print ( "text %d" {, expr} ) ---------- */
void print_stmt(void) {
    int specs, args = 0;
    if (!expect(58, "'(' is expected after print")) return;
    specs = string_lit();
    if (specs < 0) {                    /* bad format string: drop the rest of the line */
        panic(4);
        terminator();
        return;
    }
    while (currToken == 64) {
        getToken();
        expression();
        args++;
    }
    if (specs != args)
        syntax_error("print has %d format specifier(s) but %d argument(s)", specs, args);
    expect(59, "')' is missing after the print arguments");
    terminator();
}

/* ---------- SCAN (after 'scan' consumed): scan ( "%d" {, variable} ) ---------- */
/* a variable to read into: IDENT followed by [i]  .member  suffixes.
   Reports and consumes nothing on error so the caller's expect() resyncs. */
static void scan_target(void) {
    if (currToken == 10) {
        getToken();
        variable();
    } else {
        syntax_error("scan expects a variable to read into");
    }
}

void scan_stmt(void) {
    int specs, args = 0;
    if (!expect(58, "'(' is expected after scan")) return;
    specs = string_lit();
    if (specs < 0) {
        panic(4);
        terminator();
        return;
    }
    while (currToken == 64) {
        getToken();
        scan_target();
        args++;
    }
    if (specs != args)
        syntax_error("scan has %d format specifier(s) but %d variable(s)", specs, args);
    expect(59, "')' is missing after the scan variables");
    terminator();
}

/* ---------- ERROR HANDLING (after 'try' consumed): try { } but { } ---------- */
void error(void) {
    if (!open_body("an error handling body")) return;
    block();
    if (!expect(18, "'but' block for error handling is missing")) return;
    if (!open_body("an error handling body")) return;
    block();
}

/* ---------- MAIN (after 'main' consumed) ---------- */
void main_(void) {
    foundMain = 1;
    if (!expect(58, "'(' is expected for main's clause")) return;
    if (!expect(59, "')' is expected for main's clause")) return;
    if (!open_body("the function body")) return;
    block();
}

/* ---------- OUTER (top level) ---------- */
void outers(void) {
    if (currToken == 4) {
        getToken();
    } else if (currToken == -1) {
        return;
    } else if (currToken == 30) {
        getToken();
        include();
    } else if (currToken == 25) {
        getToken();
        struct_block();
    } else if (currToken == 19) {
        getToken();
        declaration();
    } else if (currToken == 20) {
        getToken();
        if (currToken == 19) getToken();
        declaration();
    } else {
        func_decl();
    }
}

/* ---------- ARRAY (after '{' consumed) ---------- */
void array(void) {
    expression();                       /* nested '{' handled in postfix() */
    while (currToken == 64) {
        getToken();
        expression();
    }
    expect(63, "'}' is expected to close the array");
}

/* ---------- DATA TYPE ( [] [] ... ) ---------- */
void data_type(void) {
    while (currToken == 60) {
        getToken();
        if (!expect(61, "invalid data type")) return;
    }
}

/* ---------- PARAMETERS (after '(' consumed; may be empty) ---------- */
void declaration_parameter(void) {
    if (currToken == 59) return;
    for (;;) {
        if (!isType(currToken)) {
            syntax_error("invalid data type for parameter");
            panic(59);
            return;
        }
        getToken();
        data_type();
        if (!expect(10, "invalid parameter identifier")) return;
        if (currToken == 64) getToken();
        else return;
    }
}

/* ---------- FUNCTION (after '(' consumed) ---------- */
void function(void) {
    declaration_parameter();
    if (!expect(59, "')' is expected to close the parameter list")) return;
    if (currToken == 62) {
        if (!open_body("the function body")) return;
        block();
    } else if (currToken == 4 || currToken == -1) {
        terminator();                   /* prototype */
    } else {
        syntax_error("must enter a '{' or terminate with newline");
        panic(4);
        terminator();
    }
}

/* ---------- FUNCTION / MAIN / GLOBAL DECLARATION (top level, starts at a type) ---------- */
void func_decl(void) {
    if (!isType(currToken)) {
        syntax_error("invalid data type");
        panic(4);
        return;
    }
    getToken();
    data_type();
    if (currToken == 31) {              /* main */
        getToken();
        main_();
    } else if (currToken == 10) {
        getToken();
        if (currToken == 58) {
            getToken();
            function();
        } else if (currToken == 45) {
            getToken();
            factor();
            terminator();
        } else if (currToken == 4 || currToken == -1) {
            terminator();
        } else {
            syntax_error("invalid syntax; must either be a function or a declaration");
            panic(4);
            terminator();
        }
    } else {
        syntax_error("invalid identifier");
        panic(10);
    }
}

/* ---------- STRUCT (after 'struct' consumed) ---------- */
void struct_block(void) {
    if (!expect(10, "invalid struct identifier")) return;
    if (!open_body("the struct body")) return;
    struct_();
}

void struct_(void) {
    for (;;) {
        if (currToken == 4) {
            getToken();
        } else if (currToken == 63) {
            getToken();
            return;
        } else if (isType(currToken)) {
            getToken();
            data_type();
            if (expect(10, "invalid struct identifier"))
                terminator();
        } else {
            syntax_error("no closing bracket found for struct");
            panic(63);
            if (currToken == 63) getToken();
            return;
        }
    }
}

/* ---------- DECLARATIONS ---------- */
/* after the type token was consumed */
void lower_declaration(void) {
    data_type();
    if (!expect(10, "invalid declaration identifier")) return;
    if (currToken == 45) {
        getToken();
        factor();
        terminator();
    } else if (currToken == 4 || currToken == -1) {
        terminator();
    } else {
        syntax_error("invalid initializer for declaration");
        panic(4);
        terminator();
    }
}

/* starts at the type token */
void declaration(void) {
    if (!isType(currToken)) {
        syntax_error("invalid data type");
        panic(4);
        return;
    }
    getToken();
    lower_declaration();
}

/* ---------- INCLUDE (after include keyword consumed): name.ext ---------- */
void include(void) {
    if (!expect(10, "invalid include file name identifier found")) return;
    if (!expect(2,  "no include file extension identifier found")) return;
    if (!expect(10, "invalid include file extension identifier")) return;
    terminator();
}

/* ---------- EXPRESSIONS ---------- */
void expression(void) {
    lower_assignment();
}

/* right-associative assignment: target (= += -= ...) expression */
void lower_assignment(void) {
    int startsWithIdent = (currToken == 10);
    logical_or();
    if (currToken >= 45 && currToken <= 49) {
        if (!startsWithIdent)
            syntax_error("invalid assignment target");
        getToken();
        lower_assignment();
    }
}

/* Binary levels are loops (left-associative). The originals recursed into
   themselves before consuming anything, which never terminates. */
void logical_or(void) {
    logical_and();
    while (currToken == 56) { getToken(); logical_and(); }
}
void logical_and(void) {
    binary_or();
    while (currToken == 55) { getToken(); binary_or(); }
}
void binary_or(void) {
    binary_xor();
    while (currToken == 41) { getToken(); binary_xor(); }
}
void binary_xor(void) {
    binary_and();
    while (currToken == 42) { getToken(); binary_and(); }
}
void binary_and(void) {
    symmetric_equality_comparison();
    while (currToken == 40) { getToken(); symmetric_equality_comparison(); }
}
void symmetric_equality_comparison(void) {
    assymmetric_equality_comparison();
    while (currToken == 54 || currToken == 57) { getToken(); assymmetric_equality_comparison(); }
}
void assymmetric_equality_comparison(void) {
    binary_bitwise();
    while (currToken > 49 && currToken < 54) { getToken(); binary_bitwise(); }
}
void binary_bitwise(void) {
    upper_arithmetic();
    while (currToken == 43 || currToken == 44) { getToken(); upper_arithmetic(); }
}
void upper_arithmetic(void) {
    lower_arithmetic();
    while (currToken == 32 || currToken == 33) { getToken(); lower_arithmetic(); }
}
void lower_arithmetic(void) {
    prefix();
    while (currToken > 33 && currToken < 37) { getToken(); prefix(); }
}

void prefix(void) {
    if (currToken == 73 || currToken == 39 || currToken == 32 || currToken == 33) {
        getToken();                     /* unary operator */
        prefix();
    } else if (currToken == 37 || currToken == 38) {   /* ++x  --x */
        getToken();
        if (!expect(10, "expected an identifier after '++'/'--'")) return;
        variable();
    } else {
        postfix();
    }
}

void postfix(void) {
    switch (currToken) {
    case 10:                            /* identifier, call, x++ */
        getToken();
        if (currToken == 58) {
            getToken();
            func_call();
        } else {
            variable();
            if (currToken == 37 || currToken == 38) getToken();
        }
        break;
    case 11: case 24: case 27: case 28: /* literals */
        getToken();
        break;
    case 65:                            /* character literal: ' id ' */
        getToken();
        if (expect(10, "invalid literal"))
            expect(65, "unterminated literal");
        break;
    case 66:                            /* string literal: " text, may hold %d %f %s %b %c " */
        string_lit();
        break;
    case 58:                            /* ( expression ) */
        getToken();
        expression();
        expect(59, "')' is missing");
        break;
    case 62:                            /* { array literal } */
        getToken();
        array();
        break;
    default:
        /* Report only. Do NOT skip tokens here: postfix() is the deepest rule and
           does not know which delimiter its caller is waiting for. Skipping to the
           newline used to eat the ')' and '{' that loop()/conditionals() needed.
           The caller's expect()/close_cond()/terminator() resyncs instead. */
        syntax_error("invalid expression");
        break;
    }
}

/* ---------- CALL (after '(' consumed) ---------- */
void func_call(void) {
    if (currToken != 59) input();
    expect(59, "missing closing parenthesis");
}

/* argument list: expr {, expr} */
void input(void) {
    expression();
    while (currToken == 64) {
        getToken();
        expression();
    }
}
