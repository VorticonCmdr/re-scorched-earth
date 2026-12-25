/* dirt.c -- dirt weapons (Ghidra segment 25a0).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v dirt.c        (this module HAS the stack check -> -N on)
 *
 * Two functions, in segment order:
 *   25a0:0009  dirt_ball_hit(x, y)    -- a growing disc of dirt
 *   25a0:0081  dirt_charge_hit(x, y)  -- a 45-degree wedge of dirt (large, FP)
 *
 * DRAFT by fork: dirt_ball_hit is fully decoded. dirt_charge_hit is a ~2KB
 * floating-point function and is drafted as a STRUCTURED SCAFFOLD ONLY (the
 * control flow and calls are faithful; the FP wedge geometry needs the
 * compile->compare loop to pin down). See the report for the uncertainty rank.
 *
 * Helper names are placeholders (real targets are far inter-module calls, i.e.
 * masked relocations -- the name does not affect the bytes, only arg
 * count/type/order and return usage do).  Globals use their ghidra names.
 */

/* ------------------------------------------------------------------ globals */

extern int   g_current_weapon;     /* e344: copy of current player's weapon   */
extern int   g_wall_type;          /* 5154: WallType; ==5 is CONCRETE         */
extern int   g_field_top;          /* ef40: first row of the playing field    */
extern int   g_field_left;         /* ef42: first column                      */
extern int   g_field_right;        /* ef3c: last column                       */
extern int   g_screen_bottom;      /* ef3a: height - 1                        */
extern int   cfg_sound;            /* ef46: SOUND setting                     */
extern int   cfg_extra_dirt;       /* 50fc: EXTRA_DIRT setting                */
extern int   g_walls_wrap;         /* 510e: 1 when wall type is Wrap-around   */
extern int   g_dirt_red;           /* dd4c: 0-63                              */
extern int   g_dirt_green;         /* dd4e: 0-63                              */
extern int   g_dirt_blue;          /* dd50: 0-63                              */
extern double g_pixel_aspect;      /* 6e5a: 1, 0.55 or 0.5                     */
extern int (*g_get_pixel)(int x, int y);   /* eef8: driver get-pixel          */

/* dd58: a far pointer to the current shot/explosion object (unnamed in the
 * symbol table; sits right after g_deflecting_player at dd54).  Its velocity
 * components live at byte offsets +0x1a,+0x1c,+0x1e,+0x20 and +0xe/+0x10. */
struct shot {
    char _pad0[0x0e];
    int  field_0e;      /* +0x0e */
    char _pad1[0x0a];
    int  v0;            /* +0x1a */
    int  v1;            /* +0x1c */
    int  v2;            /* +0x1e */
    int  v3;            /* +0x20 */
};
extern struct shot *g_current_shot;   /* dd58 (far pointer)                    */

/* weapon table at DGROUP 0x120e, 0x34 (=52) bytes per entry; the int at the
 * start of an entry is the dirt-ball radius (the animation's frame count). */
struct weapon_def {
    int  dirt_radius;   /* +0 */
    char _rest[0x32];
};
extern struct weapon_def g_weapon_table[];   /* 120e                          */

/* ---- helpers (placeholder names; far inter-module calls) ---- */
extern int sound_tone(int freq, int dur);                 /* 4571:0007        */
extern int splat_dirt_disc(int x, int y, int r,
                           int a, int b, int c);           /* 3c70:0590        */
extern int screen_blit(void);                             /* 21e6:0220        */
extern int region_a(int x, int n);                        /* 162c:0078        */
extern int region_a2(int a, int b);                       /* 162c:0104        */
extern int region_b(void);                                /* 162c:0238        */
extern int status_a(void);                                /* 3912:0465        */
extern int status_b(int a, int b);                        /* 3912:015d        */
extern int plot_cluster(int x, int y, int d, int e, int f);/* 3c70:09ca       */
extern int move_shot_to(int n);                           /* 2bf9:048b        */
extern int ftol_helper(void);                             /* 0:14df  F_FTOL@  */
extern void snd_raw(int n);                               /* 0:a281  _sound   */
extern void sys_delay(int ms);                            /* 0:9af6  _delay   */

/* ================================================================ */
/* dirt_ball_hit (25a0:0009): animate a growing disc of dirt at (x,y). */
/* FULLY DECODED.                                                      */
/* ================================================================ */
dirt_ball_hit(int x, int y)   /* K&R implicit int */
{
    int n;
    int i;

    n = g_weapon_table[g_current_weapon].dirt_radius;
    for (i = 1; i < n; i++) {
        sound_tone((i % 5 + 1) * 100, 10);
        splat_dirt_disc(x, y, i, 0x50, 0x68, 0x50);
        screen_blit();
    }
    region_a(x, n);
    status_a();
    return region_b();
}

/* ================================================================ */
/* dirt_charge_hit (25a0:0081): a 45-degree wedge of dirt, upward, or sideways  */
/* off a concrete wall.  ~2KB, heavy floating point.                            */
/*                                                                              */
/* SCAFFOLD ONLY -- the direction-flag prologue (0x92..0xfa) is decoded         */
/* faithfully below; the shot-velocity animation loop and the two wedge-fill    */
/* branches are summarised in comments and MUST be reconstructed with the       */
/* compile->compare loop.  Do not trust the FP body for bytes yet.              */
/* ================================================================ */
void dirt_charge_hit(int x, int y)
{
    int dir;          /* [bp-0x26]: -1 / 0 / +1  wedge x-direction            */
    int sideways;     /* [bp-0x28]: 0 upward, 1 sideways (off a vertical wall)*/
    int i;            /* [bp-2]                                               */
    int col;          /* [bp-4]                                               */
    int slope;        /* [bp-0x2a]                                            */
    /* doubles: [bp-0x1c] step, [bp-0x24] step copy, [bp-0xc] left, [bp-0x14] right */
    /* scratch int [bp-0x2c] for int->double (fild) conversions               */

    dir = -1;
    sideways = 0;

    if (g_current_shot == 0) {
        /* no live shot: decide the wedge direction from nearby concrete walls */
        plot_cluster(x, y, 3, 0x1519, 0x32c2);
        if (g_wall_type == 5) {                 /* CONCRETE */
            if (y < g_field_top) {
                dir = 1;
            } else if (x < g_field_left) {
                sideways = 1; dir = 1;
            } else if (x > g_field_right) {
                sideways = 1; dir = -1;
            }
        }
        /* falls through to the wedge fill at label WEDGE */
    } else {
        /* a live shot exists: animate 50 steps along the shot, throwing dirt
         * from the shot's velocity components (g_current_shot->v0..v3), with
         * sound/delay, via move_shot_to()/ftol_helper().  [bp-2] 0..0x31.
         * TODO(compile loop): reconstruct 0xfd..0x206 exactly. */
        for (i = 0; i < 0x32; i++) {
            /* rnd = move_shot_to(100) / 100.0; ... FP using v0..v3 ... */
        }
    }

/* WEDGE: common fill, label 0x207 */
    slope = g_screen_bottom / 3;
    if (sideways == 0) {
        /* step = aspect; left=(double)(x-1); right=(double)(x+1); scan rows   */
    } else {
        /* step = 1.0/aspect; left=(double)(y-1); right=(double)(y+1); scan cols*/
    }
    if (cfg_extra_dirt)
        slope = g_screen_bottom;
    else
        slope = g_screen_bottom / 3;

    /* main wedge loop 0x2a9..0x88d, slope counts down to 0:
     *   - if a shot exists, recompute the per-row FP throw (0x2b5..0x375)
     *   - fill a dirt row between the two advancing edges, testing concrete
     *     with g_get_pixel (pixel in 0x50..0x68 == dirt/own range), wrapping
     *     off field edges when g_walls_wrap; place dirt via region_a2/status_b.
     * TODO(compile loop): reconstruct exactly. */
    (void)col;
    (void)slope;
    return;
}
