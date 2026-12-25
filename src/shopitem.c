/* shopitem.c -- shop item-table helpers (Ghidra segment 26b3).
 *
 *     BCC -c -ml -N -v shopitem.c      (-N ON: stack-check prologue present)
 *
 * disable_item (26b3:0002, len 0x49, myoff 0):
 *   Scan the item table for the entry whose name matches, and clear its
 *   `available` flag (stop at the first match).
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SHOPITEM.OBJ SHOPITEM_TEXT 26b3:0002 0x49 0x0
 */

struct item {
    char *name;         /* +0x00 : far char* (off 0x11f6, seg 0x11f8 for [0]) */
    char  _pad0[0x1c];  /* +0x04 .. +0x1f */
    int   available;    /* +0x20 : (0x1216 for [0]) */
    char  _pad1[0x12];  /* +0x22 .. +0x33 -> stride 0x34 */
};

extern struct item g_items[];       /* 0x11f6 */
extern int         g_item_count;    /* 0x1bb6 */

extern int strcmp();                /* 0:0x581d (far, masked) */

disable_item(name)
char *name;
{
    int i;

    for (i = 0; i < g_item_count; i++) {
        if (strcmp(g_items[i].name, name) == 0) {
            g_items[i].available = 0;
            break;
        }
    }
}
