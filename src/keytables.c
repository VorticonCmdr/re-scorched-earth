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

extern unsigned g_getch_to_scan[];   /* 0x9510 : word table, getch code -> scan code */
extern int      g_scan_to_char[];    /* 0x9910 : word table, scan code -> character */
extern char     g_ctype[];           /* 0xc2eb : ctype flags, bit 8 (0x08) = letter */
extern int      toupper();           /* 0:21e2 */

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
    if (c < 0x80 && (g_ctype[c] & 8) && (shift & 3))
        return toupper(c);
    return c;
}
