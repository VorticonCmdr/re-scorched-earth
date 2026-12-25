/* strutil.c -- small string helpers (Ghidra segment 4f15).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v strutil.c          (this module has NO stack check -> -N off)
 *
 * Functions reconstructed so far: string_new_copy.
 */

extern unsigned strlen(char *s);        /* 0:5902 */
extern void    *malloc(unsigned n);     /* 0:1e97 */
extern char    *strcpy(char *d, char *s); /* 0:584d */

/* string_new_copy (4f15:000e): return a freshly malloc'd duplicate of s. */
char *string_new_copy(s)
char *s;
{
    char *p;

    p = malloc(strlen(s) + 1);
    strcpy(p, s);
    return p;
}
