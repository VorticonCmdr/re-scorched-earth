/* droptanks.c -- gravity: let every unsupported tank fall, settle, redraw
 * (Ghidra segment 2975).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v droptanks.c      (module HAS the stack-check prologue -> -N)
 *
 * drop_tanks: BYTE-EXACT 2/414 (-N) -- the 2 diffs are the expected TLINK
 * far-call-opt bytes for the forward intra-module calls to
 * find_unsupported_tanks (0x318) and fall_step (0x48c).  Decisive shape:
 * the two paired zero-inits are CHAINED assignments, so BC4 shares one
 * `xor ax,ax`: `g_fall_flags[i] = g_fall_dist[i] = 0;` (fall_dist stored
 * first) in the setup loop, and `t->field_12 = t->field_14 = 0;` (field_14
 * first) in the redraw loop.  But the counts/field_28 pair is two SEPARATE
 * immediate stores (`counts[r]=0; field_28=0;`), matching the build -- so the
 * chaining is a real per-statement source distinction, not a blanket rule.
 * See [[global-compound-assign]].  (drop_tanks tail-recurses on itself; that
 * self-call is a backward near call, no far-call-opt.)
 *
 * Verify (leading function):
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DROPTANK.OBJ DROPTANK_TEXT 2975:0008 0x19e 0x0
 *
 * Module 2975 functions (reconstruct ONLY drop_tanks here):
 *   2975:0008 drop_tanks              (leading, this file)
 *   2975:01a6 predict_fall_damage
 *   2975:0318 find_unsupported_tanks  (flags fallers in 5f38:ce58, returns count)
 *   2975:048c fall_step               (one gravity step for all falling tanks)
 */

/* Player record: stride 0xca (g_players at DGROUP 0xd568).  Only the fields
 * this routine touches are named; the rest is padding so the offsets and the
 * 0xca array stride come out exact. */
struct player {
    char      _pad00[0x0c];        /* 0x00 */
    int       flag_c;              /* 0x0c : "still drawn / needs erase" flag */
    int       x;                   /* 0x0e */
    int       y;                   /* 0x10 */
    int       field_12;            /* 0x12 */
    int       field_14;            /* 0x14 */
    char      _pad16[0x28 - 0x16]; /* 0x16 */
    int       field_28;            /* 0x28 */
    char      _pad2a[0xa0 - 0x2a]; /* 0x2a */
    int       index_a0;            /* 0xa0 : this tank's own slot number */
    char      _pada2[0xb2 - 0xa2]; /* 0xa2 */
    int far  *counts;              /* 0xb2 : far ptr to a per-round counter array */
    char      _padb6[0xca - 0xb6]; /* 0xb6 : pad to the 0xca stride */
};

extern struct player g_players[];  /* 0xd568 */
extern int g_num_players;          /* 0x50d4 */
extern int g_tanks_settling;       /* 0xdd5c : set while tanks are still moving */
extern int g_fall_flags[];         /* 0xce6c (-0x3194): find_unsupported sets these */
extern int g_fall_dist[];          /* 0xce80 (-0x3180): zeroed each pass */
extern int g_round_index;          /* 0xd554 : index into player->counts */

/* same-module (seg 2975) -- far calls, TLINK rewrites to nop;push cs;call near */
int find_unsupported_tanks();
int fall_step();

/* other segments (inter-segment far calls; symbols masked by cmpfn) */
extern void draw_tank_state();     /* 3912:0007 : (tank far*, int, int) */
extern void tank_reset_trail();    /* 3912:021f : (tank far*) */
extern void play_fall_sound();     /* 162c:0078 : (int value, int dur) */
extern void fall_sound_end();      /* 162c:0238 : () */
extern int  iterate_tanks();       /* 2a16:1606 : (int far*cursor, tank far* far*) */

drop_tanks()
{
    int any_fell;                  /* [bp-2]  */
    int cursor;                    /* [bp-4]  */
    struct player far *t;          /* [bp-8/-6]  */
    struct player far *t2;         /* [bp-0xc/-0xa]  */
    int saved_x[10];               /* [bp-0x20]  */
    int i;

    any_fell = 0;
    cursor = 0;
    g_tanks_settling = 1;
    for (i = 0; i < g_num_players; i++) {
        saved_x[i] = g_players[i].x;
        g_fall_flags[i] = g_fall_dist[i] = 0;
        g_players[i].flag_c = 0;
    }
    while (find_unsupported_tanks() > 0) {
        any_fell = 1;
        while (fall_step() == 0)
            ;
    }
    g_tanks_settling = 0;
    if (any_fell == 0)
        return any_fell;
    while (iterate_tanks(&cursor, &t) != 0) {
        if (g_fall_flags[t->index_a0] != 0) {
            if (t->flag_c != 0) {
                t->counts[g_round_index]--;
                if (t->counts[g_round_index] <= 0) {
                    t->counts[g_round_index] = 0;
                    t->field_28 = 0;
                }
                draw_tank_state(t, 0, 1);
                t->flag_c = 0;
            }
            t->field_12 = t->field_14 = 0;
            tank_reset_trail(t);
            t2 = t;
            draw_tank_state(t2, 1, 0);
            play_fall_sound(saved_x[t->index_a0], 0x10);
            play_fall_sound(t->x, 0x10);
        }
    }
    fall_sound_end();
    drop_tanks();
    return any_fell;
}
