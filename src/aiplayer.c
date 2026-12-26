/* aiplayer.c -- computer-player creation and naming (Ghidra segment 36e4).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v aiplayer.c      (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: random_name.
 */


char *g_names[67] = {                   /* 0x53ae: 67 far char* first names */
    "Bob", "Joe", "Ralph", "Fred", "Max", "George", "Wolfgang", "Pepe", "Ronald",
    "Arnold", "Chuck", "Doug", "Edward", "Hank", "Jacque", "Lou", "Norm", "Otto", "Ted",
    "Ajax", "Sam", "Frank", "Bubba", "Biff", "Leroy", "Newton", "Galileo", "Bach",
    "Mozart", "Gilligan", "Saddam", "Atilla", "Tito", "Castro", "Khadafi", "Amin",
    "Cleopatra", "Mussolini", "Napolean", "Juan", "Barbarella", "Antoinette", "Helen",
    "Elizabeth", "Mary", "Diane", "Zoe", "Persephone", "Esther", "Rose", "Mata Hari",
    "Moria", "Bethsheba", "Jezebel", "Guineverre", "Godiva", "Medusa", "Elvira",
    "Roseanne", "Sonja", "Charo", "Cher", "Madonna", "Grace", "Bubbles", "Tiffany",
    "Angie"
};
extern int   random_below(int n); /* 0x2bf9:048b */

/* random_name (36e4:0004): a random one of the 67 computer-player first names. */
char *random_name()
{
    return g_names[random_below(0x43)];
}
