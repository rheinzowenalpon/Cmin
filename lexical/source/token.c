#ifndef _SET
#define _SET
#include "../header/set.h"
#endif
 
 
/* Classify the identifier-shaped lexeme currently in `lexeme`. */
int keyword(void) {
    switch (lexLen) {
    case 2:
        if (lexeme[0] == 'i' && lexeme[1] == 'f') return IF;
        break;
    case 3:
        if (lexeme[0] == 'b' && lexeme[1] == 'u' && lexeme[2] == 't') return BUT;
        if (lexeme[0] == 'd' && lexeme[1] == 'e' && lexeme[2] == 'c') return DEC;
        if (lexeme[0] == 'i' && lexeme[1] == 'n' && lexeme[2] == 't') return INT_;
        if (lexeme[0] == 't' && lexeme[1] == 'r' && lexeme[2] == 'y') return TRY;
        break;
    case 4:
        if (lexeme[0] == 'b' && lexeme[1] == 'o' && lexeme[2] == 'o' && lexeme[3] == 'l') return BOOL;
        if (lexeme[0] == 'c' && lexeme[1] == 'h' && lexeme[2] == 'a' && lexeme[3] == 'r') return CHAR_;
        if (lexeme[0] == 'e' && lexeme[1] == 'l' && lexeme[2] == 's' && lexeme[3] == 'e') return ELSE;
        if (lexeme[0] == 'm' && lexeme[1] == 'a' && lexeme[2] == 'i' && lexeme[3] == 'n') return MAIN;
        if (lexeme[0] == 'n' && lexeme[1] == 'u' && lexeme[2] == 'l' && lexeme[3] == 'l') return NUL;
        if (lexeme[0] == 's' && lexeme[1] == 'c' && lexeme[2] == 'a' && lexeme[3] == 'n') return SCAN;
        if (lexeme[0] == 't' && lexeme[1] == 'r' && lexeme[2] == 'u' && lexeme[3] == 'e') return TRUE_;
        break;
    case 5:
        if (lexeme[0] == 'b' && lexeme[1] == 'r' && lexeme[2] == 'e' && lexeme[3] == 'a' && lexeme[4] == 'k') return BREAK;
        if (lexeme[0] == 'c' && lexeme[1] == 'o' && lexeme[2] == 'n' && lexeme[3] == 's' && lexeme[4] == 't') return CONST_;
        if (lexeme[0] == 'f' && lexeme[1] == 'a' && lexeme[2] == 'l' && lexeme[3] == 's' && lexeme[4] == 'e') return FALSE_;
        if (lexeme[0] == 'p' && lexeme[1] == 'r' && lexeme[2] == 'i' && lexeme[3] == 'n' && lexeme[4] == 't') return PRINT;
        if (lexeme[0] == 'w' && lexeme[1] == 'h' && lexeme[2] == 'i' && lexeme[3] == 'l' && lexeme[4] == 'e') return WHILE;
        break;
    case 6:
        if (lexeme[0] == 'r' && lexeme[1] == 'e' && lexeme[2] == 't' && lexeme[3] == 'u' && lexeme[4] == 'r' && lexeme[5] == 'n') return RETURN;
        if (lexeme[0] == 's' && lexeme[1] == 't' && lexeme[2] == 'r' && lexeme[3] == 'i' && lexeme[4] == 'n' && lexeme[5] == 'g') return STRING;
        if (lexeme[0] == 'g' && lexeme[1] == 'l' && lexeme[2] == 'o' && lexeme[3] == 'b' && lexeme[4] == 'a' && lexeme[5] == 'l') return GLOBAL;
        if (lexeme[0] == 's' && lexeme[1] == 't' && lexeme[2] == 'r' && lexeme[3] == 'u' && lexeme[4] == 'c' && lexeme[5] == 't') return STRUCT;
        break;
    case 8:
        if (lexeme[0] == 'c' && lexeme[1] == 'o' && lexeme[2] == 'n' && lexeme[3] == 't' &&
            lexeme[4] == 'i' && lexeme[5] == 'n' && lexeme[6] == 'u' && lexeme[7] == 'e') return CONTINUE;
        break;
    }
    return IDENT;
}
 
/* ======================== FORMAT SPECIFIERS ======================== */

/* The letter after a '%' inside a string: d f s b c.
   Returns the matching FMT_* token, or UNKNOWN for any other character. */
int fmtSpec(int c) {
    switch (c) {
    case 'd': return FMT_INT;       /* int    */
    case 'f': return FMT_DEC;       /* dec    */
    case 's': return FMT_STR;       /* string */
    case 'b': return FMT_BOOL;      /* bool   */
    case 'c': return FMT_CHAR;      /* char   */
    default:  return UNKNOWN;
    }
}

/* ======================== OPERATORS ======================== */
 
/* One-character operators / punctuation: looks at lexeme[0] only. */
int opNoPrefix(void) {
    switch (lexeme[0]) {
    case '\'': return S_QUOTE;
    case '"':  return D_QUOTE;
    case ',':  return COMMA;
    case '%':  return MODULO;
    case '{':  return O_SQRL;
    case '}':  return C_SQRL;
    case '[':  return O_BRACK;
    case ']':  return C_BRACK;
    case '(':  return O_PAREN;
    case ')':  return C_PAREN;
    case '.':  return DOT;
    case '$':  return INTER;
    case '^':  return BITXOR;
    case '~':  return BITNOT;
    case '+':  return ADD_OP;
    case '-':  return SUB_OP;
    case '*':  return MULT_OP;
    case '/':  return DIV_OP;
    case '&':  return BITAND;
    case '|':  return BITOR;
    case '!':  return NEGATE;
    case '<':  return LESS;
    case '>':  return GREAT;
    case '=':  return EQL;
    default:   return UNKNOWN;
    }
}
 
/* Two-character operators: looks at lexeme[0] and lexeme[1].
   Returns UNKNOWN when the pair is not a two-character operator
   (the caller then keeps the one-character token). Does not modify lexeme. */
int opWPrefix(void) {
    char a = lexeme[0];
    char b = lexeme[1];
 
    switch (a) {
    case '+':
        if (b == '+') return INCREM;
        if (b == '=') return PLSEQL;
        break;
    case '-':
        if (b == '-') return DECREM;
        if (b == '=') return MINEQL;
        break;
    case '*':
        if (b == '/') return C_COMME;
        if (b == '=') return TIMEQL;
        break;
    case '/':
        if (b == '*') return O_COMME;
        if (b == '/') return S_COMME;
        if (b == '=') return DIVEQL;
        break;
    case '&':
        if (b == '&') return COMAND;
        break;
    case '|':
        if (b == '|') return COMOR;
        break;
    case '!':
        if (b == '=') return NOTEQL;
        break;
    case '<':
        if (b == '<') return BITLFT;
        if (b == '=') return LSSEQL;
        break;
    case '>':
        if (b == '>') return BITRGHT;
        if (b == '=') return GRTEQL;
        break;
    case '=':
        if (b == '=') return EQLEQL;
        break;
    }
    return UNKNOWN;
}
