/* drawtank.c -- draw a player's tank, optionally with the barrel, in a given
 * draw/erase mode (Ghidra segment 4912).
 *
 *     BCC -c -ml -N -v drawtank.c      (-N ON: stack-check prologue present)
 *
 * draw_tank (4912:0007, len 0xea, myoff 0):
 *   Draws the tank body, then (when with_barrel == 1 and the barrel tip is set)
 *   the barrel, then either the parachute (if deployed) or -- when no chute --
 *   the shield ring when the tank still has shield energy.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DRAWTANK.OBJ DRAWTANK_TEXT 4912:0007 0xea 0x0
 *
 * Calls:
 *   draw_tank_body   39d4:0335  (far, other segment -> masked)
 *   draw_tank_barrel 4912:08d5  (forward intra-module -> 1 far-call-opt byte)
 *   draw_parachute   4912:0526  (forward intra-module -> 1 far-call-opt byte)
 *   tank_shield_amount 2a16:121f (far -> masked)
 *   draw_shield_ring 4912:091b  (forward intra-module -> 1 far-call-opt byte)
 */

struct player {
    char _pad0[4];
    int  f4;            /* +0x04 : barrel base x factor */
    int  f6;            /* +0x06 : barrel base y offset */
    char _pad8[2];
    int  chute_dy;      /* +0x0a : parachute y rise */
    int  has_chute;     /* +0x0c */
    int  x;             /* +0x0e */
    int  y;             /* +0x10 */
    int  barrel_x;      /* +0x12 : barrel tip x (0 = not set) */
    int  barrel_y;      /* +0x14 : barrel tip y */
    char _pad16[4];
    int  color;         /* +0x1a */
    char _pad1c[0x78];  /* +0x1c .. +0x93 */
    int  f94;           /* +0x94 : barrel base x factor */
};

extern void draw_tank_body();       /* 39d4:0335 (p, erase) */
extern void draw_tank_barrel();     /* 4912:08d5 (x0,y0,x1,y1,0,color) */
extern void draw_parachute();       /* 4912:0526 (x,y,c1,c2) */
extern int  tank_shield_amount();   /* 2a16:121f (p) */
extern void draw_shield_ring();     /* 4912:091b (p, erase) */

draw_tank(p, with_barrel, erase)
struct player far *p;
int with_barrel;
int erase;
{
    draw_tank_body(p, erase);
    if (with_barrel == 1) {
        if (p->barrel_x != 0)
            draw_tank_barrel(p->f94 * p->f4 + p->x, p->y + p->f6,
                             p->barrel_x, p->barrel_y, 0, p->color + 4);
    }
    if (p->has_chute != 0) {
        if (erase == 0)
            draw_parachute(p->x, p->y - p->chute_dy, p->color + 6, 0x78);
        else
            draw_parachute(p->x, p->y - p->chute_dy, 0x78, p->color + 6);
    } else {
        if (tank_shield_amount(p) > 0)
            draw_shield_ring(p, erase);
        return;
    }
}
