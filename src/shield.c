/* shield.c -- shield queries (Ghidra segment 4191).
 *
 *     BCC -c -ml -N -v shield.c        (-N on)
 */

struct shield_obj { char _pad[0xc]; int flags; };
struct player {
    char              _pad0[0x96];
    int               shield_energy;   /* +0x96 */
    char              _pad1[0x2e];
    struct shield_obj *shield;         /* +0xc6 (far) */
};

/* has_magnetic_shield (4191:0004): nonzero (the magnetic flag bits 2|4) if the
 * player has shield energy left and the shield is magnetic. */
has_magnetic_shield(p)
struct player *p;
{
    if (p->shield_energy > 0)
        return p->shield->flags & 6;
    return 0;
}
