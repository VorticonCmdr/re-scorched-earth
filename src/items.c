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
    char *name;          /* +0x00: set by set_item_names                     */
    unsigned base_price; /* +0x04                                            */
    int   bundle_size;   /* +0x06                                            */
    int   arms_level;    /* +0x08                                            */
    void (*fire)();      /* +0x0a: non-null for a weapon, null for accessory */
    int   blast_radius;  /* +0x0e                                            */
    void (*fn1)();       /* +0x10: far function pointer                      */
    void (*fn2)();       /* +0x14: far function pointer                      */
    int   scaled_radius; /* +0x18                                            */
    long  price;         /* +0x1a                                            */
    int   sold;          /* +0x1e                                            */
    int   available;     /* +0x20: cleared to disable the item               */
    char  _pad3[0x12];   /* +0x22 .. +0x33  (entry is 0x34 bytes)            */
};


extern int missile_hit();
extern int leapfrog_hit();
extern int funky_bomb_hit();
extern int mirv_hit();
extern int napalm_hit();
extern int tracer_hit();
extern int roller_hit();
extern int riot_charge_fire();
extern int riot_bomb_hit();
extern int digger_hit();
extern int dirt_ball_hit();
extern int dirt_charge_hit();
extern int earth_disrupter_hit();
extern int plasma_fire();
extern int laser_stub();

struct weapon g_weapons[48] = {         /* 0x11f6 */
    { 0, 400, 10, 0, missile_hit, 10, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 1875, 5, 0, missile_hit, 20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 3, 0, missile_hit, 40, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 12000, 1, 1, missile_hit, 75, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 2, 3, leapfrog_hit, 3, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 7000, 2, 4, funky_bomb_hit, 80, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 3, 2, mirv_hit, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 20000, 1, 4, mirv_hit, 1, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 10, 2, napalm_hit, 15, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 20000, 2, 4, napalm_hit, 20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10, 20, 0, tracer_hit, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 500, 10, 0, tracer_hit, 1, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 10, 2, roller_hit, 10, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 6000, 5, 2, roller_hit, 20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 6750, 2, 3, roller_hit, 45, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 2000, 10, 2, riot_charge_fire, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 5, 3, riot_charge_fire, 1, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 5, 3, riot_bomb_hit, 30, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 4750, 2, 3, riot_bomb_hit, 45, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 3000, 10, 0, digger_hit, -10, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 2500, 5, 0, digger_hit, -20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 6750, 2, 1, digger_hit, -35, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 10, 0, digger_hit, 10, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 16750, 5, 0, digger_hit, 20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 25000, 2, 1, digger_hit, 35, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 10, 0, dirt_ball_hit, 20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 5, 0, dirt_ball_hit, 35, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 6750, 2, 1, dirt_ball_hit, 70, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 5, 2, napalm_hit, -20, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 10, 1, dirt_charge_hit, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 10, 0, earth_disrupter_hit, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 9000, 5, 3, plasma_fire, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 5, 2, laser_stub, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 6, 2, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 15000, 5, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 20000, 5, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 20000, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 8, 2, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 5000, 10, 2, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 20000, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 25000, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 30000, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 40000, 2, 4, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 1500, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 10000, 10, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } },
    { 0, 1000, 25, 3, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } }
};
int g_item_count = 48;                  /* 0x1bb6 */
int g_items_dirty = 1;                  /* 0x1bb8 */
extern int g_weapon_count;          /* 0xe4f0 */
extern int g_accessory_count;       /* 0xe4f2 */

/* the item names: 0x1f90 to 0x206b of the message table */
extern char *g_msg_baby_missile;          /* 0x1f90 */
extern char *g_msg_missile;               /* 0x1f94 */
extern char *g_msg_baby_nuke;             /* 0x1f98 */
extern char *g_msg_nuke;                  /* 0x1f9c */
extern char *g_msg_leapfrog;              /* 0x1fa0 */
extern char *g_msg_funky_bomb;            /* 0x1fa4 */
extern char *g_msg_mirv;                  /* 0x1fa8 */
extern char *g_msg_deaths_head;           /* 0x1fac */
extern char *g_msg_napalm;                /* 0x1fb0 */
extern char *g_msg_hot_napalm;            /* 0x1fb4 */
extern char *g_msg_tracer;                /* 0x1fb8 */
extern char *g_msg_smoke_tracer;          /* 0x1fbc */
extern char *g_msg_baby_roller;           /* 0x1fc0 */
extern char *g_msg_roller;                /* 0x1fc4 */
extern char *g_msg_heavy_roller;          /* 0x1fc8 */
extern char *g_msg_plasma_blast;          /* 0x1fcc */
extern char *g_msg_riot_charge;           /* 0x1fd0 */
extern char *g_msg_riot_blast;            /* 0x1fd4 */
extern char *g_msg_riot_bomb;             /* 0x1fd8 */
extern char *g_msg_heavy_riot_bomb;       /* 0x1fdc */
extern char *g_msg_baby_digger;           /* 0x1fe0 */
extern char *g_msg_digger;                /* 0x1fe4 */
extern char *g_msg_heavy_digger;          /* 0x1fe8 */
extern char *g_msg_baby_sandhog;          /* 0x1fec */
extern char *g_msg_sandhog;               /* 0x1ff0 */
extern char *g_msg_heavy_sandhog;         /* 0x1ff4 */
extern char *g_msg_dirt_clod;             /* 0x1ff8 */
extern char *g_msg_dirt_ball;             /* 0x1ffc */
extern char *g_msg_ton_of_dirt;           /* 0x2000 */
extern char *g_msg_liquid_dirt;           /* 0x2004 */
extern char *g_msg_dirt_charge;           /* 0x2008 */
extern char *g_msg_earth_disrupter;       /* 0x2010 */
extern char *g_msg_laser;                 /* 0x2014 */
extern char *g_msg_heat_guidance;         /* 0x201c */
extern char *g_msg_bal_guidance;          /* 0x2020 */
extern char *g_msg_horz_guidance;         /* 0x2024 */
extern char *g_msg_vert_guidance;         /* 0x2028 */
extern char *g_msg_lazy_boy;              /* 0x202c */
extern char *g_msg_parachute;             /* 0x2030 */
extern char *g_msg_battery;               /* 0x2034 */
extern char *g_msg_mag_deflector;         /* 0x203c */
extern char *g_msg_shield;                /* 0x2040 */
extern char *g_msg_force_shield;          /* 0x2050 */
extern char *g_msg_heavy_shield;          /* 0x2054 */
extern char *g_msg_super_mag;             /* 0x2058 */
extern char *g_msg_auto_defense;          /* 0x2060 */
extern char *g_msg_fuel_tank;             /* 0x2064 */
extern char *g_msg_contact_trigger;       /* 0x2068 */
extern int   g_item_smoke_tracer;       /* 0xd546 */
extern int   g_item_no_guidance;        /* 0xd548 */
extern int   g_item_heat_guidance;      /* 0xd54a */
extern int   g_item_bal_guidance;       /* 0xd54c */
extern int   g_item_horz_guidance;      /* 0xd54e */
extern int   g_item_vert_guidance;      /* 0xd550 */
extern int   g_item_lazy_boy;           /* 0xd552 */
extern int   g_item_parachute;          /* 0xd554 */
extern int   g_item_battery;            /* 0xd556 */
extern int   g_item_mag_deflector;      /* 0xd558 */
extern int   g_item_shield;             /* 0xd55a */
extern int   g_item_force_shield;       /* 0xd55c */
extern int   g_item_heavy_shield;       /* 0xd55e */
extern int   g_item_super_mag;          /* 0xd560 */
extern int   g_item_auto_defense;       /* 0xd562 */
extern int   g_item_fuel_tank;          /* 0xd564 */
extern int   g_item_contact_trigger;    /* 0xd566 */

struct shield { char _pad[0x0e]; int item_index; };
extern struct shield *g_shield_ptrs[];   /* 0x61cc: [0] = no shield */

extern int cfg_arms;                /* 0x518a */
extern int cfg_useless_items;       /* 0x50fe */
extern int cfg_suspend_dirt_inv;    /* 0x5158 */
extern int cfg_tunnelling;          /* 0x513a */
extern int cfg_trace;               /* 0x5168 */
extern int cfg_falling_tanks;       /* 0x5162 */
extern int cfg_play_mode;           /* 0x5188 */

extern int  strcmp(char *a, char *b);                     /* 0:581d */
extern int  assert_failed_msg(char *msg, int a, int b, char *detail); /* 0:1d0b:0108 */
extern void load_market(void);                            /* 0x24e0:0073 */
extern void is_shot_falling();                                      /* 0x3bac:0000 */
extern void mirv_split();                                      /* 0x25d5:041b */

/* disable_item (26b3:0002): find the item whose name matches and clear its
 * available flag. */
void disable_item(char *name)
{
    int i;

    for (i = 0; i < g_item_count; i++)
        if (strcmp(g_weapons[i].name, name) == 0) {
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
        if (strcmp(g_weapons[i].name, name) == 0)
            return i;

    assert_failed_msg("equip.cpp", 0x37, 0, "Failed to identify item");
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
            if (g_weapons[i].fire == 0)
                break;
        g_weapon_count = i;
        g_accessory_count = g_item_count - g_weapon_count;

        load_market();

        g_item_smoke_tracer = find_item(g_msg_smoke_tracer);
        g_item_no_guidance = g_weapon_count - 1;
        g_item_heat_guidance = find_item(g_msg_heat_guidance);
        g_item_bal_guidance = find_item(g_msg_bal_guidance);
        g_item_horz_guidance = find_item(g_msg_horz_guidance);
        g_item_vert_guidance = find_item(g_msg_vert_guidance);
        g_item_lazy_boy = find_item(g_msg_lazy_boy);
        g_item_parachute = find_item(g_msg_parachute);
        g_item_battery = find_item(g_msg_battery);
        g_item_mag_deflector = find_item(g_msg_mag_deflector);
        g_item_shield = find_item(g_msg_shield);
        g_item_force_shield = find_item(g_msg_force_shield);
        g_item_heavy_shield = find_item(g_msg_heavy_shield);
        g_item_super_mag = find_item(g_msg_super_mag);
        g_item_auto_defense = find_item(g_msg_auto_defense);
        g_item_fuel_tank = find_item(g_msg_fuel_tank);
        g_item_contact_trigger = find_item(g_msg_contact_trigger);

        g_shield_ptrs[1]->item_index = g_item_mag_deflector;
        g_shield_ptrs[2]->item_index = g_item_shield;
        g_shield_ptrs[3]->item_index = g_item_force_shield;
        g_shield_ptrs[4]->item_index = g_item_heavy_shield;
        g_shield_ptrs[5]->item_index = g_item_super_mag;

        i = find_item(g_msg_mirv);
        g_weapons[i].fn1 = is_shot_falling;
        g_weapons[i].fn2 = mirv_split;
        i = find_item(g_msg_deaths_head);
        g_weapons[i].fn1 = is_shot_falling;
        g_weapons[i].fn2 = mirv_split;
    }

    for (i = 0; i < g_item_count; i++)
        if (g_weapons[i].arms_level > cfg_arms)
            g_weapons[i].available = 0;
        else
            g_weapons[i].available = 1;

    if (cfg_useless_items == 0) {
        if (cfg_suspend_dirt_inv == 0x64)
            disable_item(g_msg_earth_disrupter);
        if (cfg_tunnelling == 0)
            disable_item(g_msg_contact_trigger);
        if (cfg_trace != 0)
            disable_item(g_msg_smoke_tracer);
        if (cfg_falling_tanks == 0)
            disable_item(g_msg_parachute);
        if (cfg_play_mode == 1) {
            disable_item(g_msg_fuel_tank);
            disable_item(g_msg_contact_trigger);
            disable_item(g_msg_heat_guidance);
            disable_item(g_msg_bal_guidance);
            disable_item(g_msg_horz_guidance);
            disable_item(g_msg_vert_guidance);
            disable_item(g_msg_lazy_boy);
        }
        if (cfg_play_mode == 2)
            disable_item(g_msg_auto_defense);
    }
    return;
}

/* set_item_names (26b3:03d5): copy each item's name pointer from the name table
 * into g_weapons[].name.  Unrolled, one assignment per item. */
void set_item_names(void)
{
    g_weapons[0].name = g_msg_baby_missile;
    g_weapons[1].name = g_msg_missile;
    g_weapons[2].name = g_msg_baby_nuke;
    g_weapons[3].name = g_msg_nuke;
    g_weapons[4].name = g_msg_leapfrog;
    g_weapons[5].name = g_msg_funky_bomb;
    g_weapons[6].name = g_msg_mirv;
    g_weapons[7].name = g_msg_deaths_head;
    g_weapons[8].name = g_msg_napalm;
    g_weapons[9].name = g_msg_hot_napalm;
    g_weapons[10].name = g_msg_tracer;
    g_weapons[11].name = g_msg_smoke_tracer;
    g_weapons[12].name = g_msg_baby_roller;
    g_weapons[13].name = g_msg_roller;
    g_weapons[14].name = g_msg_heavy_roller;
    g_weapons[15].name = g_msg_riot_charge;
    g_weapons[16].name = g_msg_riot_blast;
    g_weapons[17].name = g_msg_riot_bomb;
    g_weapons[18].name = g_msg_heavy_riot_bomb;
    g_weapons[19].name = g_msg_baby_digger;
    g_weapons[20].name = g_msg_digger;
    g_weapons[21].name = g_msg_heavy_digger;
    g_weapons[22].name = g_msg_baby_sandhog;
    g_weapons[23].name = g_msg_sandhog;
    g_weapons[24].name = g_msg_heavy_sandhog;
    g_weapons[25].name = g_msg_dirt_clod;
    g_weapons[26].name = g_msg_dirt_ball;
    g_weapons[27].name = g_msg_ton_of_dirt;
    g_weapons[28].name = g_msg_liquid_dirt;
    g_weapons[29].name = g_msg_dirt_charge;
    g_weapons[30].name = g_msg_earth_disrupter;
    g_weapons[31].name = g_msg_plasma_blast;
    g_weapons[32].name = g_msg_laser;
    g_weapons[33].name = g_msg_heat_guidance;
    g_weapons[34].name = g_msg_bal_guidance;
    g_weapons[35].name = g_msg_horz_guidance;
    g_weapons[36].name = g_msg_vert_guidance;
    g_weapons[37].name = g_msg_lazy_boy;
    g_weapons[38].name = g_msg_parachute;
    g_weapons[39].name = g_msg_battery;
    g_weapons[40].name = g_msg_mag_deflector;
    g_weapons[41].name = g_msg_shield;
    g_weapons[42].name = g_msg_force_shield;
    g_weapons[43].name = g_msg_heavy_shield;
    g_weapons[44].name = g_msg_super_mag;
    g_weapons[45].name = g_msg_auto_defense;
    g_weapons[46].name = g_msg_fuel_tank;
    g_weapons[47].name = g_msg_contact_trigger;
}
