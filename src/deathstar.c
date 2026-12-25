/* deathstar.c -- the Death's Head / Death Star burst effect (seg 4be7).
 *
 *     BCC -c -ml -N -v deathstar.c      (-N on; -v standard; DOS name DEATHSTA.C)
 *
 * death_star_burst (4be7:000f, len 0x47a, myoff 0):   void death_star_burst(a, b)
 *   Death effect: 60 growing crosses at random places around the tank, no damage.
 *   A 10-slot round-robin scheduler: each pass advances slot (slot+1)%10 -- if
 *   free it spawns a new cross at a random angle/distance from (a,b); otherwise
 *   it erases the cross at its current size, grows it, and (if still alive)
 *   redraws it, tracking the vertical extent.  After 60 spawns, any remaining
 *   crosses are erased and the touched screen strips restored.
 *
 * Sole function in segment 4be7.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DEATHSTA.OBJ DEATHSTA_TEXT 4be7:000f 0x47a 0x0
 */

extern double g_deg2rad;        /* 0x6814 : PI/180 */
extern int    g_510e;           /* 0x510e : feature flag */
extern int    g_field_left;     /* 0xef42 */
extern int    g_field_right;    /* 0xef3c */

extern void   palette_set();        /* 456b:0005 (c, r, g, b) */
extern void   set_draw_color();     /* 3ea1:028f (c) */
extern int    random_below();       /* 2bf9:048b (n) */
extern void   place_offset();       /* 3dcc:00a1 (a, b, dy, dx, *oy, *ox) */
extern void   erase_point();        /* 39d4:0463 (u, v) */
extern void   draw_point();         /* 39d4:037b (u, v, c) */
extern void   restore_strip();      /* 162c:0104 (lo, hi) */
extern double sin();                /* 0000:13d1 */
extern double cos();                /* 0000:1204 */

void death_star_burst(a, b)
int a;
int b;
{
    int count;          /* [bp-2]  : total crosses spawned */
    int ymin;           /* di : min(sy - size) */
    int ybound;         /* [bp-4]  : max(sy + size) */
    int sy[10];         /* [bp-0x36] : cross screen y */
    int sx[10];         /* [bp-0x4a] : cross screen x */
    int ttl[10];        /* [bp-0x5e] : max size (random 1..6) */
    int size[10];       /* [bp-0x72] : current size; 0xffff = free */
    int slot;           /* si */

    palette_set(0xfa, 0x3f, 0x2d, 0x14);
    set_draw_color(0xfa);
    ymin = ybound = a;
    for (slot = 0; slot < 10; slot++)
        size[slot] = 0xffff;
    count = 0;
    slot = 0;
    while (count < 0x3c) {
        slot = (slot + 1) % 10;
        if (size[slot] < 0) {
            double rad;         /* [bp-0xe] */
            double dist;        /* [bp-0x16] */
            int dy;             /* [bp-0x18] */
            int dx;             /* [bp-0x1a] */
            double angle;       /* [bp-0x22] : (double)random, before *deg2rad */

            angle = random_below(0x168);
            rad = angle * g_deg2rad;
            dist = random_below(0xa);
            dy = (int)(sin(rad) * dist);
            dx = (int)(cos(rad) * dist);
            place_offset(a, b, dy, dx, &sy[slot], &sx[slot]);
            size[slot] = 0;
            ttl[slot] = random_below(6) + 1;
            count++;
        } else {
            erase_point(sy[slot] + size[slot], sx[slot]);
            erase_point(sy[slot] - size[slot], sx[slot]);
            erase_point(sy[slot], sx[slot] - size[slot]);
            erase_point(sy[slot], sx[slot] + size[slot]);
            size[slot]++;
            if (size[slot] > ttl[slot])
                size[slot] = 0xffff;
            if (size[slot] > 0) {
                draw_point(sy[slot] + size[slot], sx[slot], 0xfa);
                draw_point(sy[slot] - size[slot], sx[slot], 0xfa);
                draw_point(sy[slot], sx[slot] - size[slot], 0xfa);
                draw_point(sy[slot], sx[slot] + size[slot], 0xfa);
                if (sy[slot] - size[slot] < ymin)
                    ymin = sy[slot] - size[slot];
                if (sy[slot] + size[slot] > ybound)
                    ybound = sy[slot] + size[slot];
            }
        }
    }
    for (slot = 0; slot < 10; slot++) {
        if (size[slot] > 0) {
            erase_point(sy[slot] + size[slot], sx[slot]);
            erase_point(sy[slot] - size[slot], sx[slot]);
            erase_point(sy[slot], sx[slot] - size[slot]);
            erase_point(sy[slot], sx[slot] + size[slot]);
        }
    }
    if (g_510e != 0) {
        if (ymin < g_field_left || ybound > g_field_right)
            restore_strip(g_field_left, g_field_right);
    }
    return restore_strip(ymin, ybound);
}
