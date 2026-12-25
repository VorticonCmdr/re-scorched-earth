/* aiplayer.c -- computer-player creation and naming (Ghidra segment 36e4).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v aiplayer.c      (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: random_name.
 */

extern char *g_names[];          /* 0x53ae: 67 far char* first names */
extern int   random_below(int n); /* 0x2bf9:048b */

/* random_name (36e4:0004): a random one of the 67 computer-player first names. */
char *random_name()
{
    return g_names[random_below(0x43)];
}
