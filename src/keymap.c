/* keymap.c -- keyboard code translation tables (Ghidra segment 565a).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v keymap.c        (no -N: this module has no stack check)
 *
 * Two small table lookups that map between the BIOS getch() codes, keyboard
 * scan codes and characters.
 */

#include <ctype.h>

extern unsigned g_getch_to_scan[];   /* DGROUP 0x9510: getch code -> scan code */
extern unsigned g_scan_to_char[];    /* DGROUP 0x9910: scan code -> character  */

/* key_to_scancode (565a:0003): scan code for a getch() code. */
int key_to_scancode(int c)
{
    return g_getch_to_scan[c];
}

/* scancode_to_char (565a:0013): the character for a scan code; with Shift
 * (bit 0 or 1 of `shift`) a lowercase letter becomes uppercase. */
int scancode_to_char(int scancode, int shift)
{
    int ch;

    if (scancode >= 0xa8)
        return 0;
    ch = g_scan_to_char[scancode];
    if (ch < 0x80 && islower(ch) && (shift & 3))
        return toupper(ch);
    return ch;
}
