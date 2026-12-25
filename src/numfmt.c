/* numfmt.c -- format a long with thousands separators (Ghidra segment 4e50).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v numfmt.c        (no -N: this module has no stack check)
 *
 * Produces text such as "12,345".  write_digits_commas recurses to print the
 * most significant digit first, using a shared depth counter so it can insert
 * a comma after every third digit from the right.
 */

extern int g_comma_depth;        /* eef2: digits still to the right (recursion) */
extern char *g_digit_chars;      /* 6e16: pointer to "0123456789"               */
extern char g_number_buf[];      /* eea2: shared output buffer                  */

/* write_digits_commas (4e50:000c): write `num` to `out` with grouping commas;
 * returns the position after the last byte written. */
char *write_digits_commas(char *out, unsigned long num)
{
    g_comma_depth++;
    if (num >= 10)
        out = write_digits_commas(out, num / 10);
    g_comma_depth--;
    *out++ = g_digit_chars[num % 10];
    if (g_comma_depth > 0 && g_comma_depth % 3 == 0)
        *out++ = ',';
    if (g_comma_depth == 0)
        *out++ = '\0';
    return out;
}

/* write_long_commas (4e50:00a7): write a signed long to `out`, with a leading
 * minus sign for negatives. */
void write_long_commas(char *out, long value)
{
    if (value < 0) {
        *out++ = '-';
        value = -value;
    }
    g_comma_depth = 0;
    write_digits_commas(out, value);
}

/* long_to_string_commas (4e50:00f0): format into the shared buffer and return
 * it (e.g. "12,345"). */
char *long_to_string_commas(long value)
{
    write_long_commas(g_number_buf, value);
    return g_number_buf;
}
