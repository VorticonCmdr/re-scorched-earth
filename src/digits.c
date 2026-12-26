/* digits.c -- format a long with thousands separators (Ghidra segment 4e50).
 *
 *     BCC -c -ml -v digits.c            (-N OFF)
 *
 * write_digits_commas recurses one decimal digit per level, inserting a comma
 * after every third digit (counting from the right) and a terminating NUL at
 * the outermost level; g_digit_depth tracks the recursion depth.  The two
 * wrappers add a leading minus sign and expose a static result buffer.
 */


char *g_digit_chars = "0123456789";     /* 0x6e16: "0123456789" */
char g_number_buf[80];                  /* 0xeea2: result text, e.g. "12,345" */
int g_digit_depth;                      /* 0xeef2 */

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

/* write_long_commas (4e50:00a7): a leading minus for negatives, then the
 * digits. */
void write_long_commas(buf, value)
char far *buf;
long value;
{
    if (value < 0) {
        *buf++ = '-';
        value = -value;
    }
    g_digit_depth = 0;
    write_digits_commas(buf, value);
}

/* long_to_string_commas (4e50:00f0): format into the shared buffer. */
char far *long_to_string_commas(value)
long value;
{
    write_long_commas(g_number_buf, value);
    return g_number_buf;
}
