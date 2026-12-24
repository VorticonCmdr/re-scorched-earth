/* items.c -- shop item table lookups (Ghidra segment 26b3).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N items.c      (this module HAS the stack check -> -N on)
 *
 * The 48 shop items live in g_weapons[] (DGROUP 0x11f6, stride 0x34); each
 * entry begins with a far char* name and has an "available" flag at +0x20.
 * g_item_count (0x1bb6) is 48.  Names are matched with the far string compare
 * at 0:581d (returns 0 on a match).
 *
 * Only the first two functions (disable_item, find_item) are reconstructed so
 * far; setup_items and set_item_names remain.
 */

struct weapon {
    char *name;        /* +0x00: far pointer to the item's name              */
    char  _pad0[0x1c]; /* +0x04 .. +0x1f                                     */
    int   available;   /* +0x20: cleared to disable the item                 */
    char  _pad1[0x12]; /* +0x22 .. +0x33  (entry is 0x34 bytes)              */
};

extern struct weapon g_weapons[];   /* 0x11f6 */
extern int g_item_count;            /* 0x1bb6 */

extern int  item_name_cmp(char *a, char *b);                  /* 0:581d */
extern int  report_error(char *msg, int a, int b, char *detail); /* 0:1d0b:0108 */

/* disable_item (26b3:0002): find the item whose name matches and clear its
 * available flag. */
void disable_item(char *name)
{
    int i;

    for (i = 0; i < g_item_count; i++)
        if (item_name_cmp(g_weapons[i].name, name) == 0) {
            g_weapons[i].available = 0;
            break;
        }
}

/* find_item (26b3:004b): return the index of the item with this name, or report
 * a fatal error and return -1 if there is none. */
int find_item(char *name)
{
    int i;

    for (i = 0; i < g_item_count; i++)
        if (item_name_cmp(g_weapons[i].name, name) == 0)
            return i;

    report_error("item", 0x37, 0, "find_item");
    return -1;
}
