/* shotfall.c -- MIRV / Death's Head descent test (Ghidra segment 4bac).
 *
 *     BCC -c -ml -N -v shotfall.c      (-N on)
 *
 * Externs: g_projectiles 0xceb8 (far Projectile*, stride 0x6c, vy double at +0xc).
 */

struct projectile {
    char fill_0[0xc];       /* 0x00 */
    double vy;              /* 0x0c */
    char fill_14[0x6c - 0x14];
};

extern struct projectile far *g_projectiles;    /* 0xceb8 */

/* is_shot_falling (4bac:0000): true once the shot's vertical velocity is
 * negative (now descending). */
is_shot_falling(i)
int i;
{
    return g_projectiles[i].vy < 0.0;
}
