#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>

typedef enum ParsedType {
    PT_END,
    PT_INT,
    PT_REF,
    PT_LBL,
    PT_CHR,
    PT_STR,
    PT_OPN,
    PT_CLS,
    PT_SEP,
    PT_REM
} ParsedType;

typedef union {
    char * as_str;
    intptr_t as_int;
    int as_char;
} ParsedValue;

// User must provide this function.
// This allows for some input sophistication (buffered read, newline corrections)
// to be implemented outside of the scope of this library.
// (alternative: pull terminal.c inside this library; but I prefer no ifdefs in lib)
extern int read_char(FILE * infile);
// also user provided
extern void unread_char(int ch);

/**
 * This is the callback expected by the parse function.
 * The callback can retain some state by returning and receiving a value:
 * - Closing brackets receive the value from the matching opening bracket (use as start index)
 * - Values inside the same expression can pass on state (use e.g. to see if in special func)
 * To match brackets, caller should return the index of the opening bracket;
 * this is subsequently passed back with the closing bracket using 'match'.
 */
typedef intptr_t (* ParsedCallback)(ParsedType ptype, ParsedValue pv, int argn, intptr_t state);

/**
 * Get one token from input. Use 'until' to detect newlines as ends.
 */
ParsedType next_token(FILE * infile, int until, ParsedValue * pv);
