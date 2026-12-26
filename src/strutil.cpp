/* strutil.cpp -- small string helpers (Ghidra segment 4f15).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v -vi strutil.cpp          (this module has NO stack check -> -N off)
 *
 * out_of_memory lies in this module: the EXE refers to it as 4f15:0004.
 */

extern unsigned strlen(char *s);        /* 0:5902 */
extern char    *strcpy(char *d, char *s); /* 0:584d */

extern "C" void abort(...);             /* 0:1563 */

/* out_of_memory (4f15:0004): the new handler. */
void out_of_memory()
{
    abort();
}

/* string_new_copy (4f15:000e): return a freshly allocated duplicate of s. */
char *string_new_copy(char *s)
{
    char *p;

    p = new char[strlen(s) + 1];
    strcpy(p, s);
    return p;
}
