/* sysmenu.c -- system / in-game menu helpers (Ghidra segment 4891).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v sysmenu.c       (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: sysmenu_can_clear.
 */

extern int g_trace_count;   /* 0x50f8: number of shot traces drawn on screen */

/* sysmenu_can_clear (4891:0001): the Clear Screen command is enabled only while
 * there are shot traces on screen. */
sysmenu_can_clear()
{
    return g_trace_count;
}
