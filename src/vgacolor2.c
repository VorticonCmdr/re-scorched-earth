/* vgacolor2.c -- set one VGA DAC colour register via BIOS (Ghidra segment 556b).
 *
 *     BCC -c -ml -v vgacolor2.c        (-N off)
 *
 * Reconstructed so far: set_vga_color (segment-leading).
 */

#include <dos.h>

/* set_vga_color (556b:0005): BIOS int 10h, AX=1010h -- set DAC register `reg`
 * to (red, green, blue). */
set_vga_color(reg, red, green, blue)
int reg, red, green, blue;
{
    union REGS r;

    r.h.ah = 0x10;
    r.h.al = 0x10;
    r.x.bx = reg;
    r.h.dh = red;
    r.h.ch = green;
    r.h.cl = blue;
    int86(0x10, &r, &r);
}
