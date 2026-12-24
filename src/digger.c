/* digger.c -- Digger / Sandhog weapon impact and tunnelling
 * (Ghidra segment 251b).
 *
 *     BCC -c -ml -N digger.c        (-N ON: stack-check prologue present)
 *
 * digger_hit (251b:000a, len 0x116, myoff 0):
 *   If the shot struck a tank, beep and deal 10 damage (to the shield only when
 *   it hit the shield).  Otherwise, if it struck dirt inside the field, set up
 *   the tunnelling run from the weapon's tunnel count (negative = digger, twice
 *   the heads, no charge; positive = sandhog), make the dig sound, run the
 *   tunnels and settle the affected columns.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DIGGER.OBJ DIGGER_TEXT 251b:000a 0x116 0x0
 */

/* WIP: body is byte-exact INSTRUCTION-FOR-INSTRUCTION -- prologue (x->si, plain
 * `int n`->di), hit_tank temp-branch, materialized dirt check `(c>=0x50 &&
 * c<=0x68)==0`, || bounds, weapon stride 0x34, n*-2, sound block, tunnel_run,
 * mark_dirt_columns all align.
 *
 * One former "residual" turned out to be source shape: the dirt-fail path was
 * `beep(); return;`, and BC4 adds a spurious jmp after a bare call+return. The
 * exit-jump idiom `return beep(0xc8,0x28)` removes it (dirt-return is now the
 * single short jmp the build has). See [[exit-jump-idiom]].
 *
 * SOLE remaining diff: the tail `g_dirt_settle_defer=0; return;` -- BC4 4.0/4.5
 * emit `eb02; eb00` (dead-epilogue PAIR) where the 1995 build emits a single
 * `eb00`. fall-off (no return) emits ZERO jumps (loses the eb00 too); `return;`
 * emits the pair; neither yields exactly one. The eb00 is the build's; the eb02
 * is BC4's spurious add -- same genuine class-2 residual as [[return-convergence-dead-jump]]
 * (aisolve/lightning/tosser/random_direction). No call at the tail to exit-jump
 * on, so not source-reachable here; needs the exact 1995 BC4 patch-level.
 * Everything else matches (plus the expected far-call-opt byte on tunnel_run). */

struct player { char _pad[2]; };     /* only ever used as a far pointer here */

struct weapon {
    char _pad0[0x18];
    int  tunnel_count;                /* +0x18 : <0 digger (2x, no charge), >0 sandhog */
    char _pad1[0x34 - 0x1a];          /* pad to the real 0x34-byte stride */
};

extern struct player far *g_hit_player;   /* 0xe1e4 */
extern int g_hit_was_shield;              /* 0xe1e8 */
extern struct weapon g_weapons[];         /* 0x11f6, stride 0x34 */
extern int g_current_weapon;              /* 0xe344 */
extern int g_tunnels_left;                /* 0xcde8 */
extern int g_tunnel_xmin;                 /* 0xcdea */
extern int g_tunnel_xmax;                 /* 0xcdec */
extern int g_tunnel_explodes;             /* 0xcdee */
extern int g_field_left;                  /* 0xef42 */
extern int g_field_right;                 /* 0xef3c */
extern int cfg_sound;                     /* 0xef46 */
extern int g_dirt_settle_defer;           /* 0x514c (exact meaning unconfirmed) */

extern int (*g_get_pixel)();              /* 0xeef8 */
extern int beep();                        /* 5571:0007  beep(freq, ms) */
extern void hit_tank();                   /* 4912:04b2  hit_tank(p, damage, hurt) */
extern void start_tone();                 /* 0:a281 */
extern void pause_ticks();                /* 0:9af6 */
extern void speaker_off();                /* 5571:0168 */
extern void tunnel_run();                 /* 251b:05f8 (forward, this module) */
extern void mark_dirt_columns();          /* 262c:0104 */

digger_hit(x, y)
int x, y;
{
    struct player far *t;         /* [bp-2..-4] */
    int c;                        /* [bp-6] */
    int n;                        /* di (auto) : weapon tunnel count */

    if (g_hit_player != 0) {
        beep(0xc8, 0x28);
        if (g_hit_was_shield != 0) {
            t = g_hit_player;
            hit_tank(t, 0xa, 0);
        } else {
            hit_tank(g_hit_player, 0xa, 1);
        }
        return;
    }
    c = (*g_get_pixel)(x, y);
    if ((c >= 0x50 && c <= 0x68) == 0)
        return beep(0xc8, 0x28);
    if (x < g_field_left || x > g_field_right)
        return;
    n = g_weapons[g_current_weapon].tunnel_count;
    if (n < 0) {
        g_tunnel_explodes = 0;
        g_tunnels_left = n * -2;
    } else {
        g_tunnel_explodes = 1;
        g_tunnels_left = n;
    }
    if (cfg_sound != 0) {
        start_tone(0x64);
        pause_ticks(0xa);
        speaker_off();
    }
    g_dirt_settle_defer = 1;
    tunnel_run(x, y);
    mark_dirt_columns(g_tunnel_xmin, g_tunnel_xmax);
    g_dirt_settle_defer = 0;
    return;
}
