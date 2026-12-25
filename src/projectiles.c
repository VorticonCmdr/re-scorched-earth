/* projectiles.c -- the projectile pool (Ghidra segment 2a4a).
 *
 *     BCC -c -ml -N -v projectiles.c   (-N on)
 */

extern void *g_projectiles;     /* 0xceb8: far pointer to the projectile array */
extern void *malloc(unsigned n); /* 0:1e97 */

/* alloc_projectiles (2a4a:000d): allocate the projectile pool (100 * 0x6c). */
alloc_projectiles()
{
    g_projectiles = malloc(0x2a30);
}
