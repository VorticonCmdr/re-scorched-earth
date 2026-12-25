/* lightning.c -- storm lightning: the bolt line-callback, the thunder flash,
 * the strike sequence and the recursive bolt generator (Ghidra segment 480f).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v lightning.c     (this module HAS the stack check -> -N on)
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/LIGHTNIN.OBJ LIGHTNIN_TEXT 480f:000c 0x138 0x0
 *
 * Functions reconstructed so far: lightning_step (leading).
 * Module function list (seg 480f):
 *   480f:000c lightning_step   (len 0x13c to next)
 *   480f:0148 thunder
 *   480f:0219 lightning_strike
 *   480f:0390 lightning_bolt
 */

extern int  g_field_left;              /* 0xef42: first field column   */
extern int  g_field_right;             /* 0xef3c: last field column    */
extern int  g_walls_wrap;              /* 0x510e: 1 when walls are Wrap */
extern int  cfg_hostile_environment;   /* 0x513c: HOSTILE_ENVIRONMENT  */
extern int  (*g_get_pixel)(int x, int y);           /* 0xeef8 */
extern int  (*g_put_pixel)(int x, int y, int color);/* 0xeef4 */

/* lightning-bolt running state (unnamed in symbols; consecutive DGROUP ints) */
extern int  g_bolt_x;        /* 0xee34 */
extern int  g_bolt_y;        /* 0xee36 */
extern int  g_bolt_flag38;   /* 0xee38 : set 1 ("reached ground"/done) */
extern int  g_bolt_flag3a;   /* 0xee3a : set 1 ("stop stepping")       */
extern int  g_bolt_minx;     /* 0xee3c */
extern int  g_bolt_maxx;     /* 0xee3e */
extern int  g_bolt_maxy;     /* 0xee40 */
extern int  g_bolt_tank_hit; /* 0xee44 : set 1 when a tank was struck  */

struct player { char _pad[0xca]; };    /* 0xca-byte records */
extern struct player g_players[];      /* 0xd568 */

extern void hit_tank();                /* 4912:04b2 (inter-seg far call) */
extern int  random_below();            /* 3bf9:048b (inter-seg far call) */

/* lightning_step (480f:000c): the per-pixel callback walked along the bolt.
 *   - off the sides: stop (or wrap the x coordinate to the far edge);
 *   - over a tank colour (<0x50): if HOSTILE_ENVIRONMENT, deal 10 damage, then
 *     record the end point and stop;
 *   - over dirt (>=0x69): grow the damage box, burn the pixel white, and with a
 *     1-in-10 chance record the end point and stop; otherwise keep going;
 *   - over sky (0x50..0x68): paint a flicker colour and stop.
 * Returns 1 to continue the line, 0 to end it. */
lightning_step(x, y)
int x, y;
{
    int c;

    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0) {
            g_bolt_x = x;
            g_bolt_y = y;
            g_bolt_flag38 = 1;
            g_bolt_flag3a = 1;
            return 0;
        }
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    c = (*g_get_pixel)(x, y);
    if (c < 0x50) {
        if (cfg_hostile_environment != 0) {
            hit_tank(&g_players[c / 8], 0xa, 1);
            g_bolt_tank_hit = 1;
        }
        g_bolt_x = x;
        g_bolt_y = y;
        g_bolt_flag38 = 1;
        g_bolt_flag3a = 1;
        return 0;
    }
    if (c >= 0x69) {
        if (x < g_bolt_minx)
            g_bolt_minx = x;
        if (x > g_bolt_maxx)
            g_bolt_maxx = x;
        if (y > g_bolt_maxy)
            g_bolt_maxy = y;
        (*g_put_pixel)(x, y, 0xff);
        if (random_below(0xa) == 2) {
            g_bolt_x = x;
            g_bolt_y = y;
            g_bolt_flag3a = 1;
            return 0;
        }
        return 1;
    } else {
        g_bolt_x = x;
        g_bolt_y = y;
        (*g_put_pixel)(x, y, random_below(5) + 0x51);
        g_bolt_flag38 = 1;
        g_bolt_flag3a = 1;
    }
    return 0;
}

/* NOTE: the counts and the "residual" verdict below predate -v, which fixed that
 * family elsewhere.  With -v this function still differs, so it is source shape:
 * re-derive it.
 *
 * WIP: 180/312 but it is ONE spurious jump, not 180 real diffs. The bounds
 * check, wrap check, the four bolt stores and the whole tail (xor ax,ax; eb00)
 * are byte-identical to the shipped code; the entire cascade is misalignment
 * from a single extra `jmp SHARED_RETURN` that BC4 emits right after the wrap==0
 * nested `return 0` (orig 0x4a has only the one jmp to 0x140, then the wrap
 * adjust at 0x4d; mine adds a dead jmp at 0x4d).
 *
 * RE-TESTED against the digger finding: digger's analogous spurious jump was a
 * `call(); return;` and the exit-jump idiom `return call()` removed it. This one
 * is a VALUE return `return 0` out of a 4-store block to a SHARED return-0
 * epilogue -- there is no call to exit-jump on, and the 4 stores cannot collapse
 * to a single statement, so the exit-jump idiom does not apply. `else if`,
 * explicit `else`, reordering all make it worse/no better. This is the genuine
 * [[return-convergence-dead-jump]] family (a value return that jumps to a shared
 * epilogue gets doubled). Everything else is correct -- defer to the compiler-
 * pinning pass. */
