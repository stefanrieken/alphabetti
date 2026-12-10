#include <stdlib.h>
#include "tokenize.h"

// Probably want to provide these in lib as weak;
// but note that 'buf' needs initializing.
int buf;
int read_char(FILE * infile) {
    if (buf != -1) {
	int result = buf;
	buf = -1;
	return result;
    }
    return fgetc(infile);
}

void unread_char(int ch) {
    buf = ch;
}

// Example parser that counts args, matches brackets and indents:

void print_depth(int depth) {
    printf("\n");
    for(int i=0;i<depth;i++) printf("    ");
}

int parse(FILE * file, int depth) {
    ParsedType pt;
    ParsedValue pv;

    int argn=0;

    while ((pt = next_token(file, depth == 0 ? '\n' : EOF, &pv)) != PT_END || pv.as_char != EOF) {
        switch(pt) {
            case PT_STR:
                printf("%d:\"%s\" ", argn++, pv.as_str);
                free(pv.as_str);
                break;
            case PT_CHR:
                printf("%d:'%c' ", argn++, pv.as_int);
                break;
            case PT_INT:
                printf("%d:%d ", argn++, pv.as_int);
                break;
            case PT_LBL:
                printf("%d:%s ", argn++, pv.as_str);
                free(pv.as_str);
                break;
            case PT_REF:
                printf("%d:%s: ", argn++, pv.as_str);
                free(pv.as_str);
                break;
            case PT_OPN:
                printf("%d:%c ", argn++, pv.as_char);
                if (pv.as_char == '{') {
                    print_depth(depth+1);
                }
                // Recurse to match brackets and start a fresh arg count
                int close = parse(file, depth+1);
                if (!((pv.as_char == '{' && close == '}') || ((pv.as_char == '(' && close == ')')) || (pv.as_char == close)))
                    printf("Bracket count mismatch %c %c\n", pv.as_char, close);
                break;
            case PT_CLS:
                if (pv.as_char == '}') {
                    print_depth(depth-1);
                }
                printf("%d:%c ", argn, pv.as_char);
                return pv.as_char;
                break;
            case PT_SEP:
                printf("%d:%c", argn, pv.as_char);
                print_depth(depth);
                argn = 0;
                break;
            case PT_REM:
                printf("#%s\n", pv.as_str);
                free(pv.as_str);
                break;
            case PT_END:
                printf("\n");
                break;
        }
    }

    return 0;
}

int main (int argc, char ** argv) {
    buf=-1;
    if (argc < 2) { printf("usage: %s file.pasta\n", argv[0]); exit(0); }
    FILE * file = fopen(argv[1], "r");
    parse(file, 0);
    printf("\n");
    return 0;
}
