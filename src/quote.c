/* quote.c -- the random end-of-game quotation (Ghidra segment 3bf3).
 *
 *     BCC -c -ml -N -v quote.c         (-N on)
 *
 * random_quote (3bf3:000b): pick one of 15 quotations; store its number through
 * `out` if non-null; return the far pointer to the quotation text.
 * quote_author (3bf3:0044): return the far pointer to quotation n's author.
 */

struct quoterec {
    char far *text;             /* +0x00 */
    char far *author;           /* +0x04 (entry stride is 8) */
};

extern struct quoterec g_quotes[];  /* 0x5864 */
extern int random_below();          /* 2bf9:048b */

char far *random_quote(out)
int far *out;
{
    int n;

    n = random_below(15);
    if (out != 0)
        *out = n;
    return g_quotes[n].text;
}

/* quote_author (3bf3:0044): the author of quotation n. */
char far *quote_author(n)
int n;
{
    return g_quotes[n].author;
}
