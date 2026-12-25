/* items.c -- shop item table: lookups and one-time setup (Ghidra segment 26b3).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v items.c      (this module HAS the stack check -> -N on)
 *
 * The 48 shop items live in g_weapons[] (DGROUP 0x11f6, stride 0x34).  Each
 * entry begins with a far char* name; an int price at +8; a far pointer at
 * +0x0a that is non-null for a weapon and null for an accessory; two far
 * function pointers at +0x10 and +0x14; and an "available" flag at +0x20.
 * g_item_count (0x1bb6) is 48.  Names are matched with the far string compare
 * at 0:581d (returns 0 on a match).
 *
 * Reconstructed: disable_item, find_item, setup_items, set_item_names (all four).
 */

struct weapon {
    char *name;          /* +0x00: far pointer to the item's name            */
    char  _pad0[4];      /* +0x04 .. +0x07                                   */
    int   price;         /* +0x08                                            */
    char *ptr_a;         /* +0x0a: non-null for a weapon, null for accessory */
    char  _pad1[2];      /* +0x0e .. +0x0f                                   */
    void (*fn1)();       /* +0x10: far function pointer                      */
    void (*fn2)();       /* +0x14: far function pointer                      */
    char  _pad2[8];      /* +0x18 .. +0x1f                                   */
    int   available;     /* +0x20: cleared to disable the item               */
    char  _pad3[0x12];   /* +0x22 .. +0x33  (entry is 0x34 bytes)            */
};

extern struct weapon g_weapons[];   /* 0x11f6 */
extern int g_item_count;            /* 0x1bb6 */
extern int g_items_dirty;           /* 0x1bb8 */
extern int g_weapon_count;          /* 0xe4f0 */
extern int g_accessory_count;       /* 0xe4f2 */

extern char *g_item_names[];        /* name table, filled by set_item_names   */
extern int   g_special[];           /* 0xd546: cached special-item indices    */

struct method { char _pad[0x0e]; int item_index; };
extern struct method *g_method_ptrs[];   /* 0x61d0 */

extern int cfg_arms;                /* 0x518a */
extern int cfg_useless_items;       /* 0x50fe */
extern int cfg_suspend_dirt_inv;    /* 0x5158 */
extern int cfg_tunnelling;          /* 0x513a */
extern int cfg_trace;               /* 0x5168 */
extern int cfg_falling_tanks;       /* 0x5162 */
extern int cfg_play_mode;           /* 0x5188 */

extern int  item_name_cmp(char *a, char *b);                     /* 0:581d */
extern int  report_error(char *msg, int a, int b, char *detail); /* 0:1d0b:0108 */
extern void prepare_item_table(void);                            /* 0x24e0:0073 */
extern void item_fire_fn();                                      /* 0x3bac:0000 */
extern void item_draw_fn();                                      /* 0x25d5:041b */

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

/* setup_items (26b3:00a4): once after the market loads, split weapons from
 * accessories, cache the special items by name, install two weapons' fire/draw
 * functions, set availability from price, then disable items per the config. */
void setup_items(void)
{
    int i;

    if (g_items_dirty != 0) {
        g_items_dirty = 0;

        for (i = 0; i < g_item_count; i++)
            if (g_weapons[i].ptr_a == 0)
                break;
        g_weapon_count = i;
        g_accessory_count = g_item_count - g_weapon_count;

        prepare_item_table();

        g_special[0]  = find_item(g_item_names[5]);
        g_special[1]  = g_weapon_count - 1;
        g_special[2]  = find_item(g_item_names[29]);
        g_special[3]  = find_item(g_item_names[30]);
        g_special[4]  = find_item(g_item_names[31]);
        g_special[5]  = find_item(g_item_names[32]);
        g_special[6]  = find_item(g_item_names[33]);
        g_special[7]  = find_item(g_item_names[34]);
        g_special[8]  = find_item(g_item_names[35]);
        g_special[9]  = find_item(g_item_names[37]);
        g_special[10] = find_item(g_item_names[38]);
        g_special[11] = find_item(g_item_names[42]);
        g_special[12] = find_item(g_item_names[43]);
        g_special[13] = find_item(g_item_names[44]);
        g_special[14] = find_item(g_item_names[46]);
        g_special[15] = find_item(g_item_names[47]);
        g_special[16] = find_item(g_item_names[48]);

        g_method_ptrs[0]->item_index = g_special[9];
        g_method_ptrs[1]->item_index = g_special[10];
        g_method_ptrs[2]->item_index = g_special[11];
        g_method_ptrs[3]->item_index = g_special[12];
        g_method_ptrs[4]->item_index = g_special[13];

        i = find_item(g_item_names[0]);
        g_weapons[i].fn1 = item_fire_fn;
        g_weapons[i].fn2 = item_draw_fn;
        i = find_item(g_item_names[1]);
        g_weapons[i].fn1 = item_fire_fn;
        g_weapons[i].fn2 = item_draw_fn;
    }

    for (i = 0; i < g_item_count; i++)
        if (g_weapons[i].price > cfg_arms)
            g_weapons[i].available = 0;
        else
            g_weapons[i].available = 1;

    if (cfg_useless_items == 0) {
        if (cfg_suspend_dirt_inv == 0x64)
            disable_item(g_item_names[26]);
        if (cfg_tunnelling == 0)
            disable_item(g_item_names[48]);
        if (cfg_trace != 0)
            disable_item(g_item_names[5]);
        if (cfg_falling_tanks == 0)
            disable_item(g_item_names[34]);
        if (cfg_play_mode == 1) {
            disable_item(g_item_names[47]);
            disable_item(g_item_names[48]);
            disable_item(g_item_names[29]);
            disable_item(g_item_names[30]);
            disable_item(g_item_names[31]);
            disable_item(g_item_names[32]);
            disable_item(g_item_names[33]);
        }
        if (cfg_play_mode == 2)
            disable_item(g_item_names[46]);
    }
    return;
}

/* set_item_names (26b3:03d5): copy each item's name pointer from the name table
 * (g_item_names) into g_weapons[].name.  Unrolled, one assignment per item. */
void set_item_names(void)
{
    g_weapons[0].name = g_item_names[0];
    g_weapons[1].name = g_item_names[1];
    g_weapons[2].name = g_item_names[2];
    g_weapons[3].name = g_item_names[3];
    g_weapons[4].name = g_item_names[4];
    g_weapons[5].name = g_item_names[5];
    g_weapons[6].name = g_item_names[6];
    g_weapons[7].name = g_item_names[7];
    g_weapons[8].name = g_item_names[8];
    g_weapons[9].name = g_item_names[9];
    g_weapons[10].name = g_item_names[10];
    g_weapons[11].name = g_item_names[11];
    g_weapons[12].name = g_item_names[12];
    g_weapons[13].name = g_item_names[13];
    g_weapons[14].name = g_item_names[14];
    g_weapons[15].name = g_item_names[15];
    g_weapons[16].name = g_item_names[16];
    g_weapons[17].name = g_item_names[17];
    g_weapons[18].name = g_item_names[18];
    g_weapons[19].name = g_item_names[19];
    g_weapons[20].name = g_item_names[20];
    g_weapons[21].name = g_item_names[21];
    g_weapons[22].name = g_item_names[22];
    g_weapons[23].name = g_item_names[23];
    g_weapons[24].name = g_item_names[24];
    g_weapons[25].name = g_item_names[25];
    g_weapons[26].name = g_item_names[26];
    g_weapons[27].name = g_item_names[27];
    g_weapons[28].name = g_item_names[28];
    g_weapons[29].name = g_item_names[29];
    g_weapons[30].name = g_item_names[30];
    g_weapons[31].name = g_item_names[31];
    g_weapons[32].name = g_item_names[32];
    g_weapons[33].name = g_item_names[33];
    g_weapons[34].name = g_item_names[34];
    g_weapons[35].name = g_item_names[35];
    g_weapons[36].name = g_item_names[36];
    g_weapons[37].name = g_item_names[37];
    g_weapons[38].name = g_item_names[38];
    g_weapons[39].name = g_item_names[39];
    g_weapons[40].name = g_item_names[40];
    g_weapons[41].name = g_item_names[41];
    g_weapons[42].name = g_item_names[42];
    g_weapons[43].name = g_item_names[43];
    g_weapons[44].name = g_item_names[44];
    g_weapons[45].name = g_item_names[45];
    g_weapons[46].name = g_item_names[46];
    g_weapons[47].name = g_item_names[47];
}
