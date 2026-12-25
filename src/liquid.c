/* liquid.c -- liquid "drop" pool allocator (Ghidra segment 36e6).
 *
 *     BCC -c -ml -N -v liquid.c        (-N on)
 *
 * liquid_alloc_drop (36e6:000b): hand out a free drop slot (1..100), or -1 when
 * none are free.  Before the pool wraps it just bumps a cursor; after wrapping
 * it scans for a slot whose record is marked free (active == -1).
 */

struct drop {
    int  active;                /* +0x00: -1 when free */
    char _pad[4];               /* stride 6 */
};

extern struct drop g_drops[];   /* 0xe758 (indexed 1..100) */
extern int g_drop_free;         /* 0xe9b2 */
extern int g_drop_next;         /* 0xe9b4 */
extern int g_drop_wrapped;      /* 0xe9b6 */

liquid_alloc_drop()
{
    int d;

    if (g_drop_free == 0)
        return -1;
    if (g_drop_wrapped == 0) {
        d = g_drop_next;
        if (++g_drop_next >= 0x65) {
            g_drop_next = 1;
            g_drop_wrapped = 1;
        }
    } else {
        while (g_drops[g_drop_next].active != -1) {
            if (++g_drop_next >= 0x65)
                g_drop_next = 1;
        }
        d = g_drop_next;
    }
    g_drop_free--;
    return d;
}
