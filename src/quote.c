/* quote.c -- the war-quotation table (Ghidra segment 3bf3).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N quote.c
 *
 * Two tiny accessors over a 15-entry table of {text, author} far-pointer
 * pairs that lives in the data segment (DGROUP 0x5864).  This module sits
 * immediately before the random module (3bf9); quote_author's trailing
 * epilogue is what occupies 3bf9:0000..0003.
 */

/* One quotation: a far pointer to its text and one to its author.  Eight
 * bytes, so indexing is a shift-by-3 (the original's `shl bx,3`). */
struct quote {
    char *text;
    char *author;
};

extern struct quote g_quotes[];    /* DS:5864 -- the 15 quotations          */
extern int random_below(int n);    /* random.c (3bf9:048b)                  */

/* random_quote (3bf3:000b): the text of one of the 15 quotations, picked at
 * random.  If number is not null, the chosen index is stored through it too.
 * BYTE-EXACT. */
char *random_quote(int *number)
{
    int i;

    i = random_below(15);
    if (number != 0)
        *number = i;
    return g_quotes[i].text;
}

/* quote_author (3bf3:0044): the author of quotation n.  BYTE-EXACT. */
char *quote_author(int n)
{
    return g_quotes[n].author;
}
