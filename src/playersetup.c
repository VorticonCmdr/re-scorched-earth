/* playersetup.c -- new-game player setup screen (Ghidra segment 3014).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v playersetup.c   (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: key_has_glyph.
 */

extern int font_has_glyph(int c);   /* 0x4589:0a1f */

/* key_has_glyph (3014:000e): key filter of the name field -- 1 if the font has
 * a character for this key. */
key_has_glyph(c)
int c;
{
    return font_has_glyph(c);
}
