/* funky.c -- Funky Bomb direct hit (Ghidra segment 2dce).
 *
 *     BCC -c -ml -N -v funky.c         (-N on)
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
 * BYTE-EXACT with -v (1 far-call-opt byte on funky_explode).  The shield branch
 * copies g_hit_player to the local `p` first (enter 6, pushes the copy).
 * Without -v BC4 puts a dead leave;retf after the mid-function return. */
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
    return funky_explode(x, y, spread);
}
