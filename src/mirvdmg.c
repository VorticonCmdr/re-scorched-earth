/* mirvdmg.c -- apply the pooled MIRV / Death's Head warhead damage
 * (Ghidra segment 35d5).
 *
 *     BCC -c -ml -N -v mirvdmg.c       (-N on)
 *
 * mirv_apply_damage (35d5:0009, len 0x230, myoff 0):   BYTE-EXACT 0/560 (-N)
 *   void mirv_apply_damage(void)
 *
 * DECISIVE shapes (a draft with function-top doubles + fall-off was 38 diffs):
 *  - dx/dy/dmg are declared in a NESTED BLOCK (top of the outer `for (si...)`
 *    loop), NOT at function top.  That makes BC4 allocate the function-level
 *    fild-conversion scratch FIRST (at [bp-6], above the doubles) and the block
 *    locals below it (dx[-0xe], dy[-0x16], dmg[-0x18]) -- matching the build.
 *    With them at function top the scratch lands at the bottom ([bp-0x18]) and
 *    every FP slot shifts (was 36 displacement-only diffs).  See
 *    [[block-scope-local-allocation]].
 *  - `dist` is not a separate double: `dx = sqrt(dx*dx+dy*dy);` reuses dx's slot
 *    (keeps enter at 0x18).
 *  - tail is `return restore_after_flash();` (declared int) for the single
 *    trailing eb00 that converges with the early `if (g_mirv_hits==0) return;`;
 *    a bare `restore_after_flash(); return;` adds a dead eb02.  [[exit-jump-idiom]]
 * Called once all warheads of a MIRV volley have landed (g_mirv_hits of them,
 * their x/y recorded in g_mirv_landed[]).  It:
 *   1. picks the blast radius: for a MIRV-type weapon (its hit_fn == mirv_hit)
 *      radius = (int)(g_mirv_radius[weapon.p18] * g_explosion_scale); otherwise
 *      radius = weapon.p18 directly;
 *   2. returns at once if nothing landed (g_mirv_hits == 0);
 *   3. runs a white-flash animation: rotate the palette nflash times (50 in
 *      a single-screen play mode, else 5), beeping at si%10==5 / ==0, then
 *      blacks palette entries 0..24 and uploads;
 *   4. for every landed warhead, damages every living tank within radius by
 *      (int)((radius-dist)*g_mirv_damage/radius) * (g_current_weapon+1),
 *      capped to 110 if over 100, via apply_shield_hit; then redraws the blast
 *      with plot_cluster(...,draw_sky_pixel);
 *   5. clears g_mirv_hits and calls restore_after_flash.
 *
 * Segment 35d5 has 3 functions (mirv_apply_damage 0009, mirv_hit 0239,
 * mirv_split 041b); reconstruct ONLY the leading one here.  mirv_hit is
 * referenced (its address is compared against the weapon's hit_fn) -- that is
 * a backward/other-module masked relocation, not a far-call-opt.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MIRVDMG.OBJ MIRVDMG_TEXT 35d5:0009 0x230 0x0
 *
 * UNCERTAINTIES for the parent (NOT compiled by the drafting fork):
 *  - LOCAL SLOT LAYOUT is the main risk.  Observed: nflash [bp-2], radius
 *    [bp-4], an int fild-scratch [bp-6], dx [bp-0xe], dy [bp-0x16], dmg
 *    [bp-0x18], and an 8-byte sqrt-arg temp [bp-0x24]; the sqrt result (dist)
 *    REUSES dx's slot [bp-0xe] (dx is dead by then).  Declaration order below
 *    (int nflash,radius; double dx,dy,dist; int dmg) is the best guess to land
 *    dmg below the doubles; may need reordering, or dist may have to be a bare
 *    sqrt() temp rather than a named var.
 *  - si is the register for BOTH the flash loop (si=1..nflash-1) and the outer
 *    warhead loop (si=0..g_mirv_hits-1); di is the inner player loop.  No
 *    `register` keyword used -- BC4 picked si/di on its own here.
 *  - the hit_fn far-pointer compare emits SEG word first (cmp +0xc), then OFF
 *    (cmp +0xa); if BC4 orders `== mirv_hit` offset-first, swap won't be
 *    source-reachable and this needs another shape.
 *  - `dmg = (g_current_weapon + 1) * dmg;` -- (gcw+1) is loaded to ax then
 *    `imul [dmg]`; operand order guessed, may be `dmg * (gcw+1)`.
 *  - weapon.p18 (+0x18) is the field dirt.c calls dirt_radius / funky.c calls
 *    spread; here it doubles as a g_mirv_radius[] index (MIRV case) or the raw
 *    radius (else).  g_mirv_radius is int[2] at 0x529e.
 *  - snd_raw/frame_delay/sound_silence/restore_after_flash named by address
 *    only (likely Borland sound()/delay() and two game helpers).
 */

/* ---- weapon table: g_weapons[48] at DGROUP 0x11f6, stride 0x34 ---- */
struct weapon {
    char _pad0[0x0a];
    void (far *hit_fn)(int, int);   /* +0x0a off, +0x0c seg */
    char _pad0e[0x18 - 0x0e];
    int  p18;                       /* +0x18 (radius, or g_mirv_radius index) */
    char _pad1a[0x34 - 0x1a];
};
extern struct weapon g_weapons[];       /* 0x11f6 */

/* ---- players: g_players[] at DGROUP 0xd568, stride 0xca ---- */
struct player {
    char _pad0[0x0e];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    char _pad12[0x18 - 0x12];
    int  alive;                     /* +0x18 */
    char _pad1a[0xca - 0x1a];
};
extern struct player g_players[];       /* 0xd568 */

/* ---- landed-warhead positions: int pairs at DGROUP 0xe56c, stride 4 ---- */
struct mirv_landed { int x; int y; };
extern struct mirv_landed g_mirv_landed[];   /* 0xe56c */

extern int    g_current_weapon;         /* 0xe344 */
extern int    g_mirv_hits;              /* 0x529c */
extern int    g_mirv_radius[2];         /* 0x529e */
extern int    cfg_play_mode;            /* 0x5188 */
extern int    cfg_sound;                /* 0xef46 */
extern int    cfg_maxplayers;           /* 0x50d4 */
extern double g_explosion_scale;        /* 0x50da */
extern float  g_mirv_damage;            /* 0x52aa (float, loaded as dword)   */

/* far function pointers through the graphics driver table */
extern void (far *g_palette_rotate)();      /* 0xef04 : (first, count)       */
extern void (far *g_palette_set_entry)();   /* 0xef08 : (index, r, g, b)     */
extern void (far *g_palette_upload)();      /* 0xeefc : (first, count)       */

extern double sqrt();

/* this module (referenced by address for the hit_fn compare) */
extern void mirv_hit(int, int);             /* 35d5:0239 */

/* other-module / RTL helpers (far calls; bytes are masked relocations) */
extern void draw_sky_pixel(int, int);       /* 42c2:1519 (plot_cluster cb)   */
extern int  apply_shield_hit();             /* 3912:04b2 (Player*,int,int)   */
extern int  plot_cluster();                 /* 3c70:09ca (x,y,r,cb)          */
extern void snd_raw();                      /* 0:a281   (Borland sound?)     */
extern void frame_delay();                  /* 0:9af6   (Borland delay?)     */
extern void sound_silence();                /* 4571:0168                     */
extern int  restore_after_flash();          /* 1a4a:23f8                     */

void mirv_apply_damage()
{
    int nflash;                 /* [bp-2]  */
    int radius;                 /* [bp-4]  */
    int si;
    int di;

    if (g_weapons[g_current_weapon].hit_fn == mirv_hit)
        radius = (int)(g_mirv_radius[g_weapons[g_current_weapon].p18]
                       * g_explosion_scale);
    else
        radius = g_weapons[g_current_weapon].p18;

    if (g_mirv_hits == 0)
        return;

    if (cfg_play_mode == 0)
        nflash = 50;
    else
        nflash = 5;

    for (si = 1; si < nflash; si++) {
        if (cfg_sound != 0) {
            if (si % 10 == 5)
                snd_raw(100);
            if (si % 10 == 0)
                snd_raw(200);
        }
        (*g_palette_rotate)(200, 40);
        frame_delay(5);
    }
    if (cfg_sound != 0)
        sound_silence();
    for (si = 0; si < 25; si++)
        (*g_palette_set_entry)(si, 0, 0, 0);
    (*g_palette_upload)(200, 40);

    for (si = 0; si < g_mirv_hits; si++) {
        double dx, dy;          /* [bp-0xe], [bp-0x16]; dist reuses dx's slot */
        int dmg;                /* [bp-0x18] */

        for (di = 0; di < cfg_maxplayers; di++) {
            if (g_players[di].alive == 0)
                continue;
            dx = g_mirv_landed[si].x - g_players[di].x;
            dy = g_mirv_landed[si].y - g_players[di].y;
            dx = sqrt(dx * dx + dy * dy);
            if (radius > dx) {
                dmg = (int)((radius - dx) * g_mirv_damage / radius);
                dmg = (g_current_weapon + 1) * dmg;
                if (dmg > 100)
                    dmg = 110;
                apply_shield_hit(&g_players[di], dmg, 1);
            }
        }
        plot_cluster(g_mirv_landed[si].x, g_mirv_landed[si].y, radius,
                     draw_sky_pixel);
    }
    g_mirv_hits = 0;
    return restore_after_flash();
}

struct projectile {                 /* stride 0x6c */
    char   _p0[4];
    double x;                       /* +0x04 */
    double y;                       /* +0x0c */
    char   _p1[0x10];
    int    f24;
    int    f26;
    int    _p2;
    long   f2a;
    int    f2e;
    char   _p3[0x0a];
    int    flags;                   /* +0x3a */
    char   _p4[0x14];
    void (far *step_fn)();          /* +0x50: mirv_split until it has split */
    char   _p5[0x18];
};
struct hit_target { char _p0[0xa2]; int health; /* +0xa2 */ };

extern struct projectile far *g_projectiles;    /* 0xceb8 */
extern int  g_projectile_index;     /* 0xe4da */
extern int  g_mirv_count[2];        /* 0x52a2: 5, 9 */
extern int  g_mirv_spacing[2];      /* 0x52a6 */
extern int  g_mirv_warheads_left;   /* 0xcebc */
extern struct hit_target far *g_hit_player;     /* 0xe1e4 */
extern int  g_hit_was_shield;       /* 0xe1e8 */
extern int  g_shot_e34a[];          /* 0xe34a */
extern int  g_shot_e412[];          /* 0xe412 */
extern void beep();                 /* 0x4571:0007 */
extern void player_damage();        /* 0x2a16:0fe8 */
extern void draw_disc_ring();       /* 0x3c70:0590 */
extern void mark_dirt_radius();     /* 0x162c:0078 */
extern void spawn_projectile();     /* 0x1a4a:0763 */

/* mirv_hit (35d5:0239): blast of one warhead; nothing before the split. */
void mirv_hit(int x, int y)
{
    int color;
    register int i, radius;

    if (g_projectiles[g_projectile_index].step_fn != 0) {
        beep(200, 40);
        return;
    }
    if (g_weapons[g_current_weapon].hit_fn == mirv_hit)
        radius = (int)(g_mirv_radius[g_weapons[g_current_weapon].p18]
                       * g_explosion_scale);
    else
        radius = g_weapons[g_current_weapon].p18;
    if (g_hit_player != 0) {
        if (g_hit_was_shield != 0) {
            struct hit_target far *t;

            beep(1000, 10);
            t = g_hit_player;
            apply_shield_hit(t, 10, 0);
            return;
        }
        player_damage(g_hit_player, g_hit_player->health, 1);
    }
    g_mirv_landed[g_mirv_hits].x = x;
    g_mirv_landed[g_mirv_hits].y = y;
    g_mirv_hits++;
    if (g_mirv_hits == 1) {
        for (i = 0; i < 20; i++)
            (*g_palette_set_entry)(i, i * 63 / 19, 0, 0);
        for (i = 0; i < 20; i++)
            (*g_palette_set_entry)(i + 20, (19 - i) * 63 / 19, 0, 0);
        (*g_palette_rotate)(200, 40);
    }
    if (cfg_sound != 0)
        snd_raw(100);
    for (i = 1; i <= radius; i++) {
        if (cfg_sound != 0) {
            if (i % 2 != 0)
                snd_raw(100);
            else
                snd_raw(200);
        }
        color = 220 - i * 20 / radius;
        draw_disc_ring(x, y, i, color + 1, 240, color);
    }
    if (cfg_sound != 0)
        sound_silence();
    mark_dirt_radius(x, radius);
    if (cfg_play_mode != 0)
        mirv_apply_damage();
    return;
}

/* mirv_split (35d5:041b): at the top of the flight, spawn 5 or 9 warheads. */
void mirv_split(register int shot)
{
    int flags, n, off;
    int i;

    n = g_mirv_count[g_weapons[g_current_weapon].p18];
    g_projectiles[shot].step_fn = 0;
    if (cfg_play_mode == 0) {
        g_mirv_warheads_left = n;
        g_projectiles[shot].flags |= 1;
        flags = g_projectiles[shot].flags;
    } else
        flags = 0;
    beep(100, 15);
    for (i = 0; i < n; i++) {
        off = g_mirv_spacing[g_weapons[g_current_weapon].p18] * (i - (n + 1) / 2);
        if (off != 0)
            spawn_projectile(g_projectiles[shot].f2a, g_projectiles[shot].f26,
                             g_projectiles[shot].f2e, g_projectiles[shot].f24, flags,
                             g_shot_e34a[shot], g_shot_e412[shot],
                             g_projectiles[shot].x + off, g_projectiles[shot].y);
    }
    return;
}
