/* tankicon.c -- draw a tank icon (one colour, barrel at 45 deg) for the menus
 * (Ghidra segment 49d4).
 *
 *     BCC -c -ml -N -v tankicon.c      (-N ON: stack-check prologue present)
 *
 * draw_tank_icon (49d4:0007, len 0x11a, myoff 0):
 *   Draw the body pixels of a tank shape in a single colour, then draw the
 *   barrel as a line from the turret base out at a fixed angle.  The body
 *   comes from g_tank_shapes[req->type].pixels: a run of (dx,dy,colour) byte
 *   triples terminated by a dx of 0x63 (99); each pixel is plotted at
 *   (dx+x, dy+y) in the uniform colour.  The barrel tip is
 *   (base_x + cos(d)*len, base_y - sin(d)*len) and the line is drawn from the
 *   turret base to the tip.  d is a stored double (the 45-degree angle);
 *   its DGROUP offset is masked, so its value does not affect the code bytes.
 *
 *   sin (0:1204), cos (0:13d1) and the double->int conversion (ftol, 0:14df)
 *   are runtime calls (masked).  tank_icon_set_pen (3ea1:028f) and
 *   tank_icon_draw_line (3ea1:01b3) are far calls into another segment, so
 *   their targets are masked relocations (NOT far-call-opt).
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/TANKICON.OBJ TANKICON_TEXT 49d4:0007 0x11a 0x0
 */

#include <math.h>

/* g_tank_shapes: 6 records of 0x12 bytes; the pixel-triple run is a far char*
 * at offset 0 of each record (off 0x673e, seg 0x6740 for [0]). */
struct tankshape {
    char *pixels;           /* +0x00 : far char* to (dx,dy,colour) triples */
    char  _pad[0x0e];       /* +0x04 .. +0x11 -> stride 0x12 */
};
extern struct tankshape g_tank_shapes[];        /* 0x673e */

/* the draw request passed in: the tank type and the turret geometry */
struct tankicon {
    int type;               /* +0x00 : index into g_tank_shapes */
    int barrel_len;         /* +0x02 : barrel length (pixels) */
    int base_x;             /* +0x04 : turret base x, before the x offset */
    int base_y;             /* +0x06 : turret base y, before the y offset */
};

extern int (*g_put_pixel)();                    /* 0xeef4 */
extern void tank_icon_set_pen();                /* 3ea1:028f (colour) */
extern int  tank_icon_draw_line();              /* 3ea1:01b3 (x1,y1,x2,y2) */

draw_tank_icon(req, x, y, color)
struct tankicon far *req;
int x, y, color;
{
    int bx_coord;           /* [bp-2]  : barrel tip x */
    int by_coord;           /* [bp-4]  : barrel tip y */
    double d;               /* [bp-0xc]: barrel angle (45 deg), from DGROUP */
    char far *tp;           /* [bp-0x10]: walks the pixel-triple run */

    d = 0.7853981633974483;
    tp = g_tank_shapes[req->type].pixels;
    while (*tp != 0x63) {
        (*g_put_pixel)(tp[0] + x, tp[1] + y, color);
        tp += 3;
    }
    tank_icon_set_pen(color);
    by_coord = (req->base_y + y) - sin(d) * req->barrel_len;
    bx_coord = (req->base_x + x) + cos(d) * req->barrel_len;
    return tank_icon_draw_line(req->base_x + x, req->base_y + y, bx_coord, by_coord);
}
