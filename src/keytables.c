/* keytables.c -- getch/scan-code/character lookup helpers (Ghidra segment 565a).
 *
 *     BCC -c -ml -v keytables.c      (NO -N; plain push-bp prologue; DOS name KEYTABLE.C)
 *
 * Module functions (seg 565a, in order): key_to_scancode (0003),
 * scancode_to_char (0013).  The game's own code (not in the Fastgraph driver).
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/KEYTABLE.OBJ KEYTABLE_TEXT 565a:0003 0x10 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/KEYTABLE.OBJ KEYTABLE_TEXT 565a:0013 0x3e 0x10
 */

#include <ctype.h>


unsigned g_getch_to_scan[512] = {       /* 0x9510 : word table, getch code -> scan code */
    0, 0, 0, 46, 0, 0, 0, 0, 14, 15, 0, 37, 0, 28, 0, 0, 0, 16, 19, 31, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 0, 0, 0, 57, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 51, 12, 52, 0, 11, 2, 3, 4, 5,
    6, 7, 8, 9, 10, 0, 0, 0, 13, 0, 0, 0, 30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38,
    50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44, 0, 0, 0, 0, 0, 0, 30, 48, 46,
    32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45,
    21, 44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 31, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0, 16, 19, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    57, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 59,
    60, 61, 62, 63, 64, 65, 66, 67, 68, 0, 0, 71, 72, 73, 0, 75, 0, 77, 0, 79, 80, 81,
    82, 83, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 37, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60, 0
};
int g_scan_to_char[84] = {             /* 0x9910 : word table, scan code -> character */
    0, 27, 49, 50, 51, 52, 53, 54, 55, 56, 57, 48,
    45, 61, 8, 9, 113, 119, 101, 114, 116, 121, 117, 105,
    111, 112, 0, 0, 13, 0, 97, 115, 100, 102, 103, 104,
    106, 107, 108, 0, 0, 0, 0, 0, 122, 120, 99, 118,
    98, 110, 109, 44, 46, 0, 0, 0, 0, 32, 0, 315,
    316, 317, 318, 319, 320, 321, 322, 323, 324, 0, 0, 327,
    328, 329, 0, 331, 0, 333, 0, 335, 336, 337, 338, 339,
};

/* key_to_scancode (565a:0003): map a getch() code to a keyboard scan code. */
unsigned key_to_scancode(code)
int code;
{
    return g_getch_to_scan[code];
}

/* scancode_to_char (565a:0013): map a keyboard scan code to a character; when a
 * Shift bit is set, a letter is returned as a capital. */
int scancode_to_char(scancode, shift)
int scancode, shift;
{
    int c;

    if (scancode >= 0xa8)
        return 0;
    c = g_scan_to_char[scancode];
    if (c < 0x80 && islower(c) && (shift & 3))
        return toupper(c);
    return c;
}
