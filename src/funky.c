/* funky.c -- Funky Bomb direct hit (Ghidra segment 2dce).
 *
 *     BCC -c -ml -N funky.c         (-N on)
 *
 * Externs: g_weapons 0x11f6 (Weapon[48], stride 0x34; .spread int at +0x18);
 *          g_current_weapon 0xe344; g_hit_player 0xe1e4 (far Player*);
 *          g_hit_was_shield 0xe1e8; play_tone 4571:0007 (freq,dur);
 *          apply_shield_hit 3912:04b2 (Player*,int,int);
 *          apply_tank_hit   2a16:0fe8 (Player*,int,int);
 *          funky_explode 2dce:01b4 (same module, forward -> 1 far-call-opt byte).
 * (The 3912/2a16 names are by address only; bytes are the masked relocation.)
 */

struct weapon {
    char fill_0[0x18];
    int spread;                 /* +0x18 */
    char fill_1a[0x34 - 0x1a];
};

struct player {
    char fill_0[0xa2];
    int field_a2;               /* +0xa2 */
    char fill_a4[2];
};

extern struct weapon g_weapons[];           /* 0x11f6 */
extern int g_current_weapon;                /* 0xe344 */
extern struct player far *g_hit_player;     /* 0xe1e4 */
extern int g_hit_was_shield;                /* 0xe1e8 */
extern int play_tone();                     /* 4571:0007 */
extern int apply_shield_hit();              /* 3912:04b2 */
extern int apply_tank_hit();                /* 2a16:0fe8 */
extern void funky_explode();                /* 2dce:01b4 */

/* funky_bomb_hit (2dce:0000): a direct hit; if a tank was struck, either a
 * shield-absorb effect (and stop) or a tank hit, then the funky explosion.
 *
 * WIP (34-byte residual): body byte-exact -- the spread load, the far null
 * test (or seg,off; je), the far-ptr spill in the shield branch (local
 * `p = g_hit_player` -> enter 6, store [bp-4]/[bp-6], push the copy; passing
 * the global directly gave enter 2 and pushed [mem]), the tank-hit arg shape
 * (direct es:[bx+0xa2] deref + direct global pushes), and funky_explode's
 * far-call-opt tail. SOLE residual: BC4 4.0/4.5 place the one spurious dead
 * leave;retf right after the shield branch's mid-function `return` (0x5b),
 * where the 1995 build placed it at the function end (two pairs at 0x87/0x89).
 * Same count, different spot -- dead-epilogue PLACEMENT, the
 * [[return-convergence-dead-jump]] family; not source-reachable (explicit
 * trailing `return;` did not move it). */
void funky_bomb_hit(x, y)
int x, y;
{
    int spread;
    struct player far *p;

    spread = g_weapons[g_current_weapon].spread;
    if (g_hit_player != 0) {
        if (g_hit_was_shield) {
            play_tone(0x3e8, 0xa);
            p = g_hit_player;
            apply_shield_hit(p, 0xa, 0);
            return;
        }
        apply_tank_hit(g_hit_player, g_hit_player->field_a2, 1);
    }
    funky_explode(x, y, spread);
}
