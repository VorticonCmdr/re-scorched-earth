/* digits.c -- format an unsigned long with thousands separators
 * (Ghidra segment 4e50).
 *
 *     BCC -c -ml -v digits.c            (-N OFF)
 *
 * Recursive: one decimal digit per level, a comma after every third digit
 * (counting from the right), and a terminating NUL at the outermost level.
 * g_digit_depth tracks the recursion depth so the comma/NUL rules fire at
 * the right positions.
 */

extern int        g_digit_depth;    /* 0xeef2 */
extern char far  *g_digit_chars;    /* 0x6e16: "0123456789" */

/* write_digits_commas (4e50:000c): write value into buf, return the new end. */
char far *write_digits_commas(buf, value)
char far *buf;
unsigned long value;
{
    g_digit_depth++;
    if (value >= 10)
        buf = write_digits_commas(buf, value / 10);
    g_digit_depth--;
    *buf++ = g_digit_chars[value % 10];
    if (g_digit_depth > 0 && g_digit_depth % 3 == 0)
        *buf++ = ',';
    if (g_digit_depth == 0)
        *buf++ = 0;
    return buf;
}
