#include <string.h>
#include <stdlib.h>
#include "tokenize.h"

typedef bool (* CharMatcher)(int ch);

static inline
bool is_bracket_open(int ch) {
    return ch == '(' || ch == '{';
}

static inline
bool is_bracket_close(int ch) {
    return ch == ')' || ch == '}';
}
static inline
bool is_whitespace_char(int ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

bool until_quote(int ch) {
    return ch == '\"';
}

__attribute__((__weak__)) // dirty hack to allow disabling of escape by changing char
bool escape_str(int ch) {
    return ch == '\\';
}

bool escape_none(int ch) {
    return false;
}

bool until_newline(int ch) {
    return ch == '\n' || ch == EOF;
}

bool label_until(int ch) {
    return is_bracket_open(ch) || is_bracket_close(ch) || is_whitespace_char(ch) || until_quote(ch) ||
        ch == '\'' || ch == ';' || ch == ':' || ch == EOF;
}

int next_non_whitespace_char(FILE * infile, int until) {
    int ch = read_char(infile);
    while (ch != until && ch != EOF && is_whitespace_char(ch)) ch = read_char(infile);
    return ch;
}

int parse_int(FILE * infile, int radix) {
    // Allow letters for numbers 10 and higher, dependent on radix
    int result = 0;
    int ch = read_char(infile);
    int normalized = ch;
    if (ch >= 'a' && ch <= 'z') normalized = '0'+10+(ch-'a');
    else if (ch >= 'A' && ch <= 'Z') normalized = '0'+10+(ch-'A');
    while(normalized >= '0' && normalized <= '0'+radix) {
        result = (result * radix) + (normalized-'0');
        ch = read_char(infile);
        normalized = ch;
        if (ch >= 'a' && ch <= 'z') normalized = '0'+10+(ch-'a');
        else if (ch >= 'A' && ch <= 'Z') normalized = '0'+10+(ch-'A');
        else if (ch < '0' || ch > '9') break;
    }
    unread_char(ch); // last char read was not part of number
    return result;
}

char * escapes = "nrtfe";
char * ctrlchars = "\n\r\t\f\e";
int escape_next_char(FILE * infile) {
   int ch = read_char(infile);
   if (ch >= '0' && ch <= '8') {
       unread_char(ch);
       ch = parse_int(infile, 8); // octal (we follow C here)
   } else if (ch == 'x') {
       ch = parse_int(infile, 16);
   } else {
       for (int j=0; j<strlen(escapes); j++) {
           if (escapes[j] == ch) { ch = ctrlchars[j]; break; }
       }
       // if not a defined escape value, just use char value
   }
   return ch;
}

#define BUF_SIZE (sizeof(char) * 256)
char * parse_str(FILE * infile, CharMatcher until, CharMatcher escape) {
    char * buffer = malloc(BUF_SIZE);
    int buf_size = BUF_SIZE;
    int i=0;

    int ch = read_char(infile);

    while(!until(ch)) {
        if(escape(ch)) {                   // for strings: is backslash?
            ch = escape_next_char(infile); // then interpret next value
        }

        buffer[i++] = ch;
        if (i % buf_size == 0) {
            buf_size += BUF_SIZE;
            buffer = realloc(buffer, buf_size);
        }
        ch = read_char(infile);
    }
    buffer[i++] = '\0';
    unread_char(ch);
    return buffer;
}

ParsedType next_token(FILE * infile, int until, ParsedValue * value) {
    int ch = next_non_whitespace_char(infile, until);
    if (ch == until || ch == EOF) {
       	value->as_char = ch; return PT_END;
    } else if (ch == '#') {
        value->as_str = parse_str(infile, until_newline, escape_none);
        return PT_REM;
    } else if (ch >= '0' && ch <= '9') {
        int radix=10;
        if (ch == '0') {
            radix = 8;              // in C a leading zero means octal
            ch = read_char(infile); // unless followed by a specific letter
            if (ch == 'b') { radix= 2; }
            else if (ch == 'x') { radix=16; }
            else unread_char(ch);
        } else unread_char(ch);
        value->as_int = parse_int(infile, radix);
        return PT_INT;
    } else if (ch == '\'') {
        ch = read_char(infile);
        if (ch == '\\') ch = escape_next_char(infile);
        value->as_char = ch;
        read_char(infile); // closing quote
        return PT_CHR;
    } else if (ch == '\"') {
        value->as_str = parse_str(infile, until_quote, escape_str);
        read_char(infile); // discard closing quote
	return PT_STR;
    } else if (is_bracket_open(ch)) {
        value->as_char = ch;
        return PT_OPN;
     } else if (is_bracket_close(ch)) {
        value->as_char = ch;
        return PT_CLS;
     } else if (ch == ';') {
        value->as_char = ch;
        return PT_SEP;
     } else {
        unread_char(ch); // Is first char of label
        value->as_str = parse_str(infile, label_until, escape_none);
        int ch = next_non_whitespace_char(infile, until);
        if (ch == ':') return PT_LBL;
        // else
        unread_char(ch);
        return PT_REF;
     }
}
