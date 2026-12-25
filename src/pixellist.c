/* pixellist.c -- screen effects over a list of pixels (Ghidra segment 37d2).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v pixellist.c     (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: clear_pixel_list.
 */

struct pix { int x; int y; int color; };     /* 6-byte pixel record */

extern void put_sky_pixel(int x, int y);     /* 0x32c2:1519 */

/* clear_pixel_list (37d2:000b): restore the sky colour under each pixel in a
 * list, offset by (xoff,yoff). */
clear_pixel_list(xoff, yoff, list, count)
int xoff;
int yoff;
struct pix *list;
int count;
{
    int i;

    for (i = 0; i < count; i++) {
        put_sky_pixel(list->x + xoff, list->y + yoff);
        list++;
    }
    return;
}
