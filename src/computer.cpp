/* computer.cpp -- the turn of a computer player, and what it buys (Ghidra
 * segment 21b5).
 *
 *     BCC -c -ml -N -v -vi computer.cpp
 */
#include <dos.h>
#include "player.h"

struct Weapon {                         /* 0x34 bytes */
    char *name;
    char _p04[0x14];
    int  blast;                         /* +0x18 */
    long price;                         /* +0x1a */
    int  sold;                          /* +0x1e */
    int  available;                     /* +0x20 */
    char _p22[0x12];
};

struct AiMethod {
    char *name;
    void (*buy)(Player *p);
    void (*aim)(Player *p);
    void (*after_shot)(Player *p);
};

extern Weapon g_weapons[];              /* 0x11f6 */
extern char *g_msg_moron;               /* 0x2074 */
extern char *g_msg_shooter;             /* 0x2078 */
extern char *g_msg_poolshark;           /* 0x207c */
extern char *g_msg_tosser;              /* 0x2080 */
extern char *g_msg_chooser;             /* 0x2084 */
extern char *g_msg_spoiler;             /* 0x2088 */
extern char *g_msg_cyborg;              /* 0x208c */
extern int  g_fast_mode;                /* 0x50f0 */
extern int  g_leave_game;               /* 0x50f6 */
extern int  g_cfg_5100;                 /* 0x5100 */
extern int  cfg_computers_buy;          /* 0x515e */
extern Player *g_current_player;        /* 0x5182 */
extern int  cfg_play_mode;              /* 0x5188 */
extern Shield *g_shield_mag;            /* 0x61d0 */
extern Shield *g_shield_shield;         /* 0x61d4 */
extern Shield *g_shield_force;          /* 0x61d8 */
extern Shield *g_shield_heavy;          /* 0x61dc */
extern Shield *g_shield_super_mag;      /* 0x61e0 */
extern int  g_item_parachute;           /* 0xd554 */
extern int  g_item_battery;             /* 0xd556 */
extern int  g_item_mag_deflector;       /* 0xd558 */
extern int  g_item_shield;              /* 0xd55a */
extern int  g_item_force_shield;        /* 0xd55c */
extern int  g_item_heavy_shield;        /* 0xd55e */
extern int  g_item_super_mag;           /* 0xd560 */
extern Player g_players[];              /* 0xd568 */
extern int  g_mass_kill;                /* 0xe1e2 */
extern int  g_field_bottom;             /* 0xef38 */

extern void buy_item(Player *p, int item);                      /* 0x0dbc:0364 */
extern arbint player_get_cash(Player *p);                       /* 0x1089:0038 */
extern int  count_tanks_by_side(Player *p, int *left, int *right);      /* 0x1276:014e */
extern int  barrel_is_clear(Player *p, int *distance);          /* 0x1276:0286 */
extern int  kb_poll_scan();                                     /* 0x21e6:0220 */
extern void fire_weapon();                                      /* 0x28b5:1102 */
extern void cycle_weapon(int step);                             /* 0x28b5:13c0 */
extern void player_change_power(Player *p, int d);              /* 0x2a16:0abe */
extern void player_set_power(Player *p, int power);             /* 0x2a16:0b6e */
extern void player_damage(Player *p, int damage, int by_shot);  /* 0x2a16:0fe8 */
extern void player_turn_barrel(Player *p, int d);               /* 0x2a16:12e0 */
extern int  is_enemy(Player *a, Player *b);                     /* 0x2a16:198d */
extern void shield_activate(Player *p, Shield *s, void *w);     /* 0x3191:0455 */
extern int  current_aim_angle();                                /* 0x3912:0ad4 */
extern void debug_printf(char *fmt, ...);                       /* 0x3e60:000d */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */

extern void moron_buy(Player *p);                               /* 0x262c:004e */
extern void moron_aim(Player *p);                               /* 0x262c:0241 */
extern void shooter_aim(Player *p);                             /* 0x320d:007e */
extern void shooter_after_shot(Player *p);                      /* 0x320d:0380 */
extern void poolshark_aim(Player *p);                           /* 0x315d:000c */
extern void poolshark_after_shot(Player *p);                    /* 0x315d:0241 */
extern void tosser_aim(Player *p);                              /* 0x3b6b:0007 */
extern void tosser_after_shot(Player *p);                       /* 0x3b6b:00fe */
extern void chooser_aim(Player *p);                             /* 0x1132:000f */
extern void chooser_after_shot(Player *p);                      /* 0x1132:00f0 */
extern void spoiler_aim(Player *p);                             /* 0x34b2:0163 */
extern void spoiler_after_shot(Player *p);                      /* 0x34b2:02f3 */
extern void cyborg_aim(Player *p);                              /* 0x14c8:03e3 */
extern void cyborg_after_shot(Player *p);                       /* 0x14c8:0501 */

void ai_buy(Player *p);
void debug_check_ai_aim();

AiMethod g_ai_methods[7] = {            /* 0x0272 */
    { 0, moron_buy, moron_aim, 0 },
    { 0, ai_buy, shooter_aim, shooter_after_shot },
    { 0, ai_buy, poolshark_aim, poolshark_after_shot },
    { 0, ai_buy, tosser_aim, tosser_after_shot },
    { 0, ai_buy, chooser_aim, chooser_after_shot },
    { 0, ai_buy, spoiler_aim, spoiler_after_shot },
    { 0, ai_buy, cyborg_aim, cyborg_after_shot }
};
AiMethod *g_ai_method_list[7] = {       /* 0x02e2 */
    &g_ai_methods[0], &g_ai_methods[1], &g_ai_methods[2], &g_ai_methods[3],
    &g_ai_methods[4], &g_ai_methods[5], &g_ai_methods[6]
};
int  g_ai_type_count = 7;               /* 0x02fe */

/* computer_turn (21b5:0003) */
void computer_turn()
{
    int i, step;

    for (i = 0; i < 10; i++)
        if (is_enemy(g_current_player, &g_players[i]) != 0)
            g_current_player->not_a_target[i] = 0;
        else
            g_current_player->not_a_target[i] = 1;
    if (g_current_player->target != 0 && g_current_player->target->alive == 0)
        g_current_player->target = 0;
    while (g_current_player->inventory[g_item_battery] > 0 && g_current_player->health < 85) {
        beep(2000, 40);
        g_current_player->inventory[g_item_battery]--;
        player_damage(g_current_player, -10, 1);
    }
    g_ai_methods[g_current_player->computer_type - 1].aim(g_current_player);
    if (g_current_player->alive == 0)
        return;
    if (g_current_player->aim_power < 0)
        g_current_player->aim_power = 0;
    if (g_current_player->aim_power > g_current_player->health * 10)
        g_current_player->aim_power = g_current_player->health * 10;
    if (g_current_player->aim_angle < 0)
        g_current_player->aim_angle = 0;
    if (g_current_player->aim_angle > 180)
        g_current_player->aim_angle = 180;
    if (g_current_player->inventory[g_current_player->aim_weapon] == 0)
        g_current_player->aim_weapon = 0;
    if (g_current_player->shield_energy == 0) {
        Shield *s;

        s = 0;
        if (g_current_player->inventory[g_item_mag_deflector] > 0)
            s = g_shield_mag;
        if (g_current_player->inventory[g_item_shield] > 0)
            s = g_shield_shield;
        if (g_current_player->inventory[g_item_force_shield] > 0)
            s = g_shield_force;
        if (g_current_player->inventory[g_item_heavy_shield] > 0)
            s = g_shield_heavy;
        if (g_current_player->inventory[g_item_super_mag] > 0)
            s = g_shield_super_mag;
        if (s != 0)
            shield_activate(g_current_player, s, 0);
    }
    if (g_current_player->inventory[g_item_parachute] > 0) {
        if (g_field_bottom - g_current_player->y > 10)
            g_current_player->parachute_ready = 1;
        else
            g_current_player->parachute_ready = 0;
        if (g_cfg_5100 != 0) {
            g_current_player->parachute_threshold = 5;
            if (g_current_player->inventory[g_item_battery] > 0)
                g_current_player->parachute_threshold = 10;
        }
    }
    kb_poll_scan();
    if (g_mass_kill != 0 || g_leave_game != 0)
        return;
    while (g_current_player->power != g_current_player->aim_power) {
        if (g_fast_mode != 0)
            player_set_power(g_current_player, g_current_player->aim_power);
        else {
            int d = g_current_player->aim_power - g_current_player->power;
            if (d < -15)
                d = -15;
            else if (d > 15)
                d = 15;
            player_change_power(g_current_player, d);
        }
        kb_poll_scan();
        if (g_mass_kill != 0 || g_leave_game != 0)
            return;
    }
    while (current_aim_angle() != g_current_player->aim_angle) {
        kb_poll_scan();
        if (g_mass_kill != 0 || g_leave_game != 0)
            return;
        if (g_fast_mode == 0)
            delay(10);
        if (current_aim_angle() > g_current_player->aim_angle)
            player_turn_barrel(g_current_player, -1);
        else
            player_turn_barrel(g_current_player, 1);
    }
    if (g_current_player->aim_weapon < g_current_player->weapon)
        step = 1;
    else
        step = -1;
    while (g_current_player->weapon != g_current_player->aim_weapon)
        cycle_weapon(step);
    kb_poll_scan();
    if (g_mass_kill != 0 || g_leave_game != 0)
        return;
    if (cfg_play_mode != 0)
        return;
    debug_check_ai_aim();
    fire_weapon();
    if (g_current_player->alive == 0)
        return;
    if (g_current_player->computer_type == 0)
        return;
    kb_poll_scan();
    if (g_mass_kill != 0 || g_leave_game != 0)
        return;
    if (g_ai_methods[g_current_player->computer_type - 1].after_shot != 0)
        g_ai_methods[g_current_player->computer_type - 1].after_shot(g_current_player);
    return;
}

/* computer_buy (21b5:04df) */
void computer_buy(Player *p)
{
    if (cfg_computers_buy == 0)
        return;
    g_ai_methods[p->computer_type - 1].buy(p);
    return;
}

/* ai_buy (21b5:05f7) */
void ai_buy(Player *p)
{
    int i;

    if (player_get_cash(p) > 50000L) {
        if (p->inventory[g_item_heavy_shield] == 0
            && player_get_cash(p) > g_weapons[g_item_heavy_shield].price
            && g_weapons[g_item_heavy_shield].available != 0)
            buy_item(p, g_item_heavy_shield);
        if (p->inventory[g_item_force_shield] == 0
            && player_get_cash(p) > g_weapons[g_item_force_shield].price
            && g_weapons[g_item_force_shield].available != 0)
            buy_item(p, g_item_force_shield);
    }
    if (p->inventory[g_item_shield] == 0
        && player_get_cash(p) > g_weapons[g_item_shield].price
        && g_weapons[g_item_shield].available != 0)
        buy_item(p, g_item_shield);
    if (p->inventory[g_item_parachute] == 0
        && player_get_cash(p) > g_weapons[g_item_parachute].price
        && g_weapons[g_item_parachute].available != 0) {
        p->parachute_ready = 1;
        buy_item(p, g_item_parachute);
    }
    for (i = 2; i > 0; i--)
        while (player_get_cash(p) > g_weapons[i].price && g_weapons[i].available != 0
               && p->inventory[i] < 5)
            buy_item(p, i);
    if (p->inventory[g_item_battery] < 8
        && player_get_cash(p) > g_weapons[g_item_battery].price
        && g_weapons[g_item_battery].available != 0)
        buy_item(p, g_item_battery);
    return;
}

/* ai_pick_weapon (21b5:0abc) */
void ai_pick_weapon(Player *p)
{
    int clear, distance;
    int i;

    clear = barrel_is_clear(p, &distance);
    if (clear == 0) {
        p->aim_weapon = 0;
        return;
    }
    for (i = 3; i > 0; i--)
        if (p->inventory[i] > 0 && g_weapons[i].blast < distance) {
            p->aim_weapon = i;
            return;
        }
    p->aim_weapon = p->weapon;
    return;
}

/* debug_check_ai_aim (21b5:0b3b) */
void debug_check_ai_aim()
{
    int left, right;

    count_tanks_by_side(g_current_player, &left, &right);
    if ((g_current_player->facing == 1 && right == 0)
        || (g_current_player->facing == -1 && left == 0))
        debug_printf("Some dumb tank: %s\n",
                     g_ai_methods[g_current_player->computer_type - 1].name);
    return;
}

/* set_ai_type_names (21b5:0bab) */
void set_ai_type_names()
{
    g_ai_methods[0].name = g_msg_moron;
    g_ai_methods[1].name = g_msg_shooter;
    g_ai_methods[2].name = g_msg_poolshark;
    g_ai_methods[3].name = g_msg_tosser;
    g_ai_methods[4].name = g_msg_chooser;
    g_ai_methods[5].name = g_msg_spoiler;
    g_ai_methods[6].name = g_msg_cyborg;
}
