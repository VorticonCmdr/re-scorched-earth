/* vgacolor.c -- VGA palette BIOS helpers (Ghidra segment 556b).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v vgacolor.c      (no -N: no stack-check prologue)
 *
 * Two thin wrappers over INT 10h that program the VGA DAC: one DAC colour
 * register (function 1010h) and the screen-border/overscan colour (1001h).
 */

#include <dos.h>

/* set_vga_color (556b:0005): INT 10h / AX=1010h -- load DAC register `index`
 * with the 6-bit components red/green/blue. */
void set_vga_color(int index, int red, int green, int blue)
{
    union REGS r;

    r.h.ah = 0x10;
    r.h.al = 0x10;
    r.x.bx = index;
    r.h.dh = red;
    r.h.ch = green;
    r.h.cl = blue;
    int86(0x10, &r, &r);
}

/* set_overscan_color (556b:003f): INT 10h / AX=1001h -- set the overscan
 * (screen border) colour. */
void set_overscan_color(int color)
{
    union REGS r;

    r.h.ah = 0x10;
    r.h.al = 1;
    r.h.bh = color;
    int86(0x10, &r, &r);
}
