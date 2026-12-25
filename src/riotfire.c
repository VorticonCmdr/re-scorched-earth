/* riotfire.c -- Riot Charge / Riot Blast fire routine (Ghidra segment 3f76).
 *
 *     BCC -c -ml -N -v riotfire.c      (-N ON: stack-check prologue present)
 *
 * riot_charge_fire (3f76:000d, len 0x104, myoff 0):
 *   Clears a wedge of dirt around the turret.  Looks up the weapon's riot kind
 *   (0 = Charge, 1 = Blast) to get the scaled ring count and the half-angle,
 *   flashes DAC entry 0xfe, then draws the wedge outward (ring by ring, rising
 *   beep) and clears it inward (falling beep), and finally marks the dirt
 *   columns that changed.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/RIOTFIRE.OBJ RIOTFIRE_TEXT 3f76:000d 0x104 0x0
 */

struct weapon {
    char _pad0[0x18];
    int  blast_kind;        /* +0x18: 0 Riot Charge, 1 Riot Blast */
    char _pad1[0x1a];       /* -> stride 0x34 */
};
struct player { char _pad0[0xe]; int x; /* +0x0e */ };

extern struct weapon g_weapons[];           /* 0x11f6, stride 0x34 */
extern int           g_current_weapon;      /* 0xe344 */
extern int           g_riot_radius[2];      /* 0x60f8 */
extern int           g_riot_half_angle[2];  /* 0x60fc */
extern double        g_explosion_scale;     /* 0x50da */
extern int           g_riot_min_col;        /* 0xec50 */
extern int           g_riot_max_col;        /* 0xec52 */
extern struct player far *g_current_player;  /* 0x5182 */

extern int  current_aim_angle();    /* 0x3912:0ad4 */
extern void riot_arc();             /* 0x3f76:01c1 (forward intra-module) */
extern void set_vga_color();        /* 0x456b:0005 */
extern void beep();                 /* 0x4571:0007 */
extern void mark_dirt_radius();     /* 0x162c:0078 */
extern void mark_dirt_columns();    /* 0x162c:0104 */

riot_charge_fire(x, y)
int x, y;
{
    register int a2;        /* di: angle2 (barrel + half-angle) */
    register int i;         /* si: ring index */
    int angle1;             /* [bp-2]: barrel - half-angle */
    int nrings;             /* [bp-4]: scaled radius (ring count) */
    int halfang;            /* [bp-6] */
    /* [bp-8] is the compiler's fild temp for radius * g_explosion_scale */

    nrings = (int)(g_riot_radius[g_weapons[g_current_weapon].blast_kind]
                   * g_explosion_scale);
    halfang = g_riot_half_angle[g_weapons[g_current_weapon].blast_kind];

    g_riot_min_col = 0x3e8;
    g_riot_max_col = 0;

    a2 = current_aim_angle();
    angle1 = a2 - halfang;
    a2 += halfang;

    set_vga_color(0xfe, 0x28, 0xf, 0xf);

    for (i = 1; i < nrings; i++) {
        riot_arc(x, y, angle1, a2, i, 1);
        beep(i * 1000, 0xa);
    }
    for (i = 1; i < nrings; i++) {
        riot_arc(x, y, angle1, a2, i, 0);
        beep((0xa - i) * 1000, 0xa);
    }

    mark_dirt_radius(g_current_player->x, 0x10);
    mark_dirt_columns(g_riot_min_col, g_riot_max_col);
}
