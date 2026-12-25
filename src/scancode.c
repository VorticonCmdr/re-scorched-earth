/* scancode.c -- getch-code to keyboard-scan-code table lookup
 * (Ghidra segment 565a).
 *
 *     BCC -c -ml -v scancode.c          (-N OFF)
 */

extern int g_scancode_table[];      /* near int[] at DGROUP 0x9510 */

/* key_to_scancode (565a:0003): map an extended getch code to its scan code. */
key_to_scancode(code)
int code;
{
    return g_scancode_table[code];
}
