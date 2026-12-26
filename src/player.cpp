/* player.cpp -- the Player class (Ghidra segment 3a16). The file name is the
 * original one (see the assertions).
 *
 *     BCC -c -ml -N -v -vi player.cpp
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dos.h>
#include "player.h"

struct Weapon {                         /* 0x34 bytes */
    char _p00[6];
    int  bundle;                        /* +0x06 */
    char _p08[0x12];
    long price;                         /* +0x1a */
    char _p1e[2];
    int  available;                     /* +0x20 */
    char _p22[0x12];
};

struct Color {
    int  red, green, blue;
};

extern AiType g_ai_types[];             /* 0x0272 */
extern Weapon g_weapons[];              /* 0x11f6 */
extern int  g_item_count;               /* 0x1bb6 */
extern char *g_msg_unknown;             /* 0x2090 */
extern char *g_msg_sentient;            /* 0x2094 */
extern char *g_msg_sentient_q;          /* 0x2098 */
extern int  cfg_maxplayers;             /* 0x50d4 */
extern int  g_turn_active;              /* 0x50d6 */
extern int  g_in_round;                 /* 0x50e2 */
extern long g_start_health;             /* 0x50e4 */
extern int  cfg_team_mode;              /* 0x50ea */
extern int  g_mayhem;                   /* 0x50f2 */
extern int  g_auto_defense_panel;       /* 0x5108 */
extern int  cfg_sky;                    /* 0x5110 */
extern int  cfg_status_bar;             /* 0x5142 */
extern int  cfg_scoring;                /* 0x5148 */
extern long cfg_initial_cash;           /* 0x516a */
extern Player *g_current_player;        /* 0x5182 */
extern int  cfg_play_mode;              /* 0x5188 */
extern int  g_status_y;                 /* 0x518e */
extern Shield *g_shield_ptrs[];         /* 0x61cc */
extern int  g_item_no_guidance;         /* 0xd548 */
extern int  g_item_battery;             /* 0xd556 */
extern int  g_item_fuel_tank;           /* 0xd564 */
extern Player g_players[];              /* 0xd568 */
extern int  g_shot_deflected;           /* 0xdd52 */
extern Player *g_deflecting_player;     /* 0xdd54 */
extern int  g_tanks_settling;           /* 0xdd5c */
extern unsigned char g_shadow_palette[256][3]; /* 0xdd5e */
extern char g_text_buffer[];            /* 0xe05e */
extern int  g_status_power_x;           /* 0xe9d6 */
extern int  g_status_angle_label_x;     /* 0xe9d8 */
extern int  g_status_angle_x;           /* 0xe9da */
extern int  g_status_name_x;            /* 0xe9dc */
extern int  g_status_max_power_x;             /* 0xe9ea */
extern int  g_color_text;               /* 0xef22 */
extern int  g_color_panel;              /* 0xef28 */
extern int  cfg_sound;                  /* 0xef46 */
extern int  (*g_get_pixel)(int x, int y);                       /* 0xeef8 */
extern void (*g_fill_rect)(int x1, int y1, int x2, int y2, int color);  /* 0xef14 */

extern void bigint_write(arbint *n, FILE *f);                   /* 0x0aa8:039d */
extern void bigint_read(arbint *n, FILE *f);                    /* 0x0aa8:0413 */
extern void assert_failed(char *file, long line);               /* 0x1d0b:00da */
extern arbint player_get_cash(Player *p);                       /* 0x1089:0038 */
extern void set_all_player_palettes();                          /* 0x2014:1a52 */
extern void award_damage(Player *shooter, Player *target, long amount, int hit_shield); /* 0x3098:0308 */
extern void status_draw_power_bar(Player *p);                   /* 0x3249:0662 */
extern void status_draw_health_bar(Player *p);                  /* 0x3249:070f */
extern void set_shadow_color(int index, int red, int green, int blue, int f);   /* 0x32c2:0a26 */
extern void status_draw_guidance(Player *p);                    /* 0x3713:0164 */
extern void draw_tank(Player *p, int mode, int f);              /* 0x3912:0007 */
extern void erase_tank(Player *p);                              /* 0x3912:015d */
extern int  update_barrel(Player *p);                           /* 0x3912:021f */
extern void draw_barrel_line(int x1, int y1, int x2, int y2, int color, int limit); /* 0x3912:08d5 */
extern void walk_tank_outline(Player *p, void (*fn)(int x, int y));     /* 0x39d4:0636 */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */
extern char *string_new_copy(const char *s);                    /* 0x3f15:000e */
extern void set_vga_color(int index, int red, int green, int blue);     /* 0x456b:0005 */
extern void beep(int freq, int ms);                             /* 0x4571:0007 */
extern void speaker_off();                                      /* 0x4571:0168 */
extern void draw_text(int x, int y, char *s);                   /* 0x4589:0684 */

#define assert(x) if (x) ; else assert_failed("player.cpp", (long)__LINE__)

Color g_player_colors[10] = {           /* 0x57e2 */
    { 63, 10, 10 }, { 35, 55, 10 }, { 40, 20, 63 }, { 63, 63, 10 }, { 10, 63, 63 },
    { 63, 10, 63 }, { 60, 60, 60 }, { 63, 40, 20 }, { 20, 63, 40 }, { 0, 0, 63 }
};
int  g_contrast_count = 0;              /* 0x581e */

void player_update_max_power(Player *p);
void player_set_power(Player *p, int power);
void player_set_angle(Player *p, int facing, int angle);
void player_set_mag_charge(Player *p, int charge);

/* player_construct (3a16:0005) */
Player::Player()
{
    name = 0;
    inventory = new int[g_item_count + 1];
}

/* player_destruct (3a16:00a3) */
Player::~Player()
{
    delete[] name;
    delete[] inventory;
}

/* player_assign (3a16:0146): only what a picture of the tank needs */
Player &Player::operator=(const Player &src)
{
    int length;

    if (this != &src) {
        length = strlen(src.name) + 1;
        delete[] name;
        name = new char[length];
        strcpy(name, src.name);
        memcpy(inventory, src.inventory, (g_item_count + 1) * 2);
        color = src.color;
        red = src.red;
        green = src.green;
        blue = src.blue;
        tank_type = src.tank_type;
    }
    return *this;
}

/* player_start_round (3a16:0245) */
void player_start_round(Player *p)
{
    int i;

    p->alive = 1;
    p->trigger_on = 0;
    p->max_health = g_start_health;
    p->health = p->max_health;
    p->barrel_x = p->barrel_y = 0;
    p->shield_energy = 0;
    p->guidance = g_item_no_guidance;
    p->target = 0;
    p->ai_method = 0;
    for (i = 0; i < 10; i++) {
        p->grudge_round[i] = 0;
        p->not_a_target[i] = 0;
    }
    p->power = 200;
    player_update_max_power(p);
    return;
}

/* player_init (3a16:0320) */
void player_init(Player *p, int index)
{
    int i;

    p->index = index;
    p->red = g_player_colors[p->index].red;
    p->green = g_player_colors[p->index].green;
    p->blue = g_player_colors[p->index].blue;
    p->team = index;
    p->shield_energy = 0;
    p->shield = g_shield_ptrs[0];
    p->parachute_ready = 0;
    p->parachute_threshold = 5;
    p->computer_type = 0;
    p->type_hidden = -1;
    p->rounds_won = 0;
    p->color = index * 8;
    p->weapon = 0;
    p->shots_in_flight = 0;
    p->inventory[0] = 99;
    for (i = 1; i < g_item_count; i++)
        if (g_mayhem != 0 && g_weapons[i].available != 0)
            p->inventory[i] = 99;
        else
            p->inventory[i] = 0;
    for (i = 0; i < cfg_maxplayers; i++)
        p->grudge_game[i] = 0;
    p->fuel = 0;
    p->score = 0L;
    p->interest = 0L;
    if (cfg_team_mode != 2)
        p->cash = cfg_initial_cash;
    else
        p->cash = 0L;
    return;
}

/* player_save (3a16:04bf) */
void player_save(Player *p, FILE *f)
{
    int length;

    fwrite(p, 0xb2, 1, f);
    length = strlen(p->name) + 1;
    fwrite(&length, 2, 1, f);
    fwrite(p->name, 1, length, f);
    fwrite(p->inventory, 2, g_item_count, f);
    bigint_write(&p->score, f);
    bigint_write(&p->cash, f);
    bigint_write(&p->interest, f);
}

/* player_load (3a16:05a2) */
void player_load(Player *p, FILE *f)
{
    int length;

    fread(p, 0xb2, 1, f);
    fread(&length, 2, 1, f);
    delete[] p->name;
    p->name = new char[length];
    fread(p->name, 1, length, f);
    fread(p->inventory, 2, g_item_count, f);
    bigint_read(&p->score, f);
    bigint_read(&p->cash, f);
    bigint_read(&p->interest, f);
    p->shield = g_shield_ptrs[0];
    p->ai_method = 0;
    return;
}

/* tank_can_move (3a16:06be) */
int tank_can_move(Player *p)
{
    return p->tank_type == 0 || p->tank_type == 1 ? 0 : 1;
}

/* player_fuel (3a16:06e9) */
int player_fuel(Player *p)
{
    return p->inventory[g_item_fuel_tank] * 10 + p->fuel;
}

/* player_use_fuel (3a16:0718) */
void player_use_fuel(Player *p, int amount)
{
    p->fuel -= amount;
    while (p->fuel < 0 && p->inventory[g_item_fuel_tank] > 0) {
        p->fuel += 10;
        p->inventory[g_item_fuel_tank]--;
    }
    if (p->fuel < 0)
        p->fuel = 0;
}

/* player_get_score (3a16:0819): Greedy counts money and unused items */
arbint Player::get_score()
{
    int i;

    if (cfg_scoring == 2) {
        arbint worth;

        worth = player_get_cash(this);
        for (i = 1; i < g_item_count; i++)
            if (inventory[i] > 0)
                worth += (long)((double)inventory[i] * g_weapons[i].price
                                / g_weapons[i].bundle * 0.8);
        return worth;
    }
    return score;
}

/* player_set_name (3a16:09bf) */
void player_set_name(Player *p, char *name)
{
    char *end;

    while (isspace(*name))
        name++;
    if (p->name != 0 && strcmp(name, p->name) == 0)
        return;
    delete[] p->name;
    if (*name == 0)
        p->name = string_new_copy("Joe");
    else {
        p->name = string_new_copy(name);
        for (end = p->name + strlen(p->name) - 1; p->name < end && isspace(*end); end--)
            *end = 0;
    }
}

/* player_change_power (3a16:0abe) */
void player_change_power(Player *p, int delta)
{
    if (cfg_sound == 1)
        sound(20);
    player_set_power(p, p->power + delta);
    if (cfg_sound == 1)
        speaker_off();
}

/* player_update_max_power (3a16:0b03) */
void player_update_max_power(Player *p)
{
    p->max_power = 1000 * p->health / p->max_health;
    if (p->power > p->max_power)
        player_set_power(p, p->max_power);
}

/* player_set_power (3a16:0b6e) */
void player_set_power(Player *p, int power)
{
    if (power < 0)
        power = 0;
    else if (p->max_power < power)
        power = p->max_power;
    if (p->power != power) {
        p->power = power;
        if (cfg_play_mode == 1)
            status_draw_power_bar(p);
        else if (g_turn_active != 0 && g_current_player == p) {
            sprintf(g_text_buffer, "%4d", p->power);
            (*g_fill_rect)(g_status_power_x, g_status_y, g_status_angle_label_x - 1,
                           g_status_y + 11, g_color_panel);
            set_draw_color(g_color_text);
            draw_text(g_status_power_x, g_status_y, g_text_buffer);
        }
    }
}

/* player_compare_rank (3a16:0c71) */
int player_compare_rank(Player *a, Player *b)
{
    if (cfg_scoring != 2 && a->rounds_won != b->rounds_won)
        return a->rounds_won - b->rounds_won;
    return a->get_score() - b->get_score() < 0 ? -1 : 1;
}

/* player_draw_max_power (3a16:0d78): a damaged tank gets darker */
void player_draw_max_power(Player *p)
{
    int damage;
    double level;
    int i;

    damage = 100 * (p->max_health - p->health) / p->max_health;
    if (cfg_sky != 6)
        for (i = 1; i < 4; i++) {
            level = (100 - i * damage / 3) / 100.0;
            set_shadow_color(p->color + i, p->red * level, p->green * level, p->blue * level, 1);
        }
    if (cfg_status_bar != 0) {
        if (cfg_play_mode == 1)
            status_draw_health_bar(p);
        else if (g_turn_active != 0 && g_current_player == p) {
            long power;

            power = 1000 * p->health / p->max_health;
            sprintf(g_text_buffer, "%4ld", power < 0 ? 0L : power);
            (*g_fill_rect)(g_status_power_x, g_status_y + 12, g_status_angle_label_x - 1,
                           g_status_y + 23, g_color_panel);
            set_draw_color(g_color_text);
            draw_text(g_status_max_power_x, g_status_y + 12, g_text_buffer);
        }
    }
    return;
}

/* tank_falls_dead (3a16:0f44): killed by a fall */
void tank_falls_dead(Player *p)
{
    int i;

    for (i = 0; i < 4; i++)
        set_vga_color(p->color + i, 63, 20, 20);
    beep(100, 15);
    delay(5);
    beep(200, 10);
    delay(10);
    beep(100, 20);
    if (p->shield_energy != 0) {
        draw_tank(p, 0, 1);
        p->shield_energy = 0;
        draw_tank(p, 0, 0);
    }
    return;
}

/* player_damage (3a16:0fe8): a negative amount heals */
void player_damage(Player *p, int amount, int by_shot)
{
    int done;
    int old;

    old = p->health;
    if (amount < 0) {
        p->health -= amount;
        if (p->health > p->max_health)
            p->health = p->max_health;
        if (old != p->health) {
            player_draw_max_power(p);
            player_update_max_power(p);
        }
        return;
    }
    if (amount <= p->health)
        done = amount;
    else {
        done = p->health;
        if (done < 0)
            done = 0;
    }
    if (amount > 0) {
        if (g_tanks_settling == 0 && by_shot != 0 && g_current_player != 0) {
            p->grudge_game[g_current_player->index]++;
            p->grudge_round[g_current_player->index]++;
        }
        award_damage(g_current_player, p, done, 0);
        p->health -= amount;
        if (old > 0 && p->health <= 0 && g_tanks_settling != 0)
            tank_falls_dead(p);
        while (cfg_play_mode == 1 && p->inventory[g_item_battery] > 0 && p->health > 0
               && p->health < p->max_health - 10) {
            p->inventory[g_item_battery]--;
            p->health += 10;
        }
    }
    player_draw_max_power(p);
    player_update_max_power(p);
    return;
}

/* player_get_mag_charge (3a16:11f6) */
int player_get_mag_charge(Player *p)
{
    if (p->shield_energy == 0)
        return 0;
    return p->mag_charge;
}

/* player_shield_percent (3a16:121f) */
int player_shield_percent(Player *p)
{
    int percent;

    if (p->shield_energy == 0)
        return 0;
#line 365
    assert(p->shield != 0);
    assert(p->shield->max_energy > 0);
    percent = (double)p->shield_energy / p->shield->max_energy * 100.0;
    if (percent == 100 && p->shield_energy != p->shield->max_energy)
        percent = 99;
    if (percent == 0)
        percent = 1;
    return percent;
}

/* player_turn_barrel (3a16:12e0) */
void player_turn_barrel(Player *p, int delta)
{
    int angle, facing;

    facing = p->facing;
    if (facing == 1) {
        angle = p->angle + delta;
        if (angle == 91) {
            angle = 89;
            facing = -1;
        } else if (angle == -1) {
            angle = 0;
            facing = -1;
        }
    } else {
        angle = p->angle - delta;
        if (angle == -1) {
            angle = 0;
            facing = 1;
        } else if (angle == 91) {
            angle = 89;
            facing = 1;
        }
    }
    player_set_angle(p, facing, angle);
    return;
}

/* player_set_angle (3a16:135d) */
void player_set_angle(Player *p, int facing, int angle)
{
    int energy;
    Player *tank;
    char buffer[20];

    if (g_in_round != 0 && p->facing != facing && p->turret_dx != 0) {
        energy = p->shield_energy;
        p->shield_energy = 0;
        erase_tank(p);
        p->facing = facing;
        p->shield_energy = energy;
        tank = p;
        draw_tank(tank, 1, 0);
    }
    p->facing = facing;
    p->angle = angle;
    if (g_in_round != 0) {
        if (cfg_sound == 1)
            sound(20);
        if (cfg_play_mode != 1) {
            sprintf(buffer, "%2d", g_current_player->angle);
            (*g_fill_rect)(g_status_angle_x, g_status_y, g_status_name_x - 1, g_status_y + 11,
                           g_color_panel);
            set_draw_color(g_color_text);
            draw_text(g_status_angle_x, g_status_y, buffer);
        }
    }
    if (update_barrel(p) != 0 && g_in_round != 0)
        draw_barrel_line(g_current_player->facing * g_current_player->turret_dx
                             + g_current_player->x,
                         g_current_player->y + g_current_player->turret_dy,
                         g_current_player->barrel_x, g_current_player->barrel_y, 0,
                         g_current_player->color + 4);
    if (g_in_round != 0 && cfg_sound == 1)
        speaker_off();
    return;
}

/* player_set_guidance (3a16:14e9) */
void player_set_guidance(Player *p, int item)
{
    if (p->guidance == item)
        return;
    p->guidance = item;
    if (g_auto_defense_panel == 0 && cfg_status_bar != 0)
        status_draw_guidance(p);
    return;
}

/* player_use_guidance (3a16:1530) */
int player_use_guidance(Player *p)
{
    if (p->guidance == g_item_no_guidance)
        return p->guidance;
    if (p->inventory[p->guidance] <= 0) {
        player_set_guidance(p, g_item_no_guidance);
        return p->guidance;
    }
    p->inventory[p->guidance]--;
    return p->guidance;
}

/* player_use_magnet (3a16:15a6) */
void player_use_magnet(Player *p)
{
    player_set_mag_charge(p, p->mag_charge - 1);
    g_shot_deflected = 1;
    g_deflecting_player = p;
    return;
}

/* player_set_mag_charge (3a16:15e3) */
void player_set_mag_charge(Player *p, int charge)
{
    if (charge < 0)
        charge = 0;
    p->mag_charge = charge;
    return;
}

/* next_player (3a16:1606) */
int next_player(int *cursor, Player **p)
{
    if (*cursor < cfg_maxplayers) {
        *p = &g_players[*cursor];
        (*cursor)++;
        return 1;
    }
    return 0;
}

/* next_living_player (3a16:1648) */
int next_living_player(int *cursor, Player **p)
{
    while (*cursor < cfg_maxplayers) {
        if (g_players[*cursor].alive != 0) {
            *p = &g_players[*cursor];
            (*cursor)++;
            return 1;
        }
        (*cursor)++;
    }
    return 0;
}

/* player_type_name (3a16:1715): a human with less than a tenth of the best
 * score is only "Sentient?" */
char *player_type_name(Player *p, int reveal)
{
    if (p->computer_type == 0) {
        Player *q;
        int cursor = 0;
        arbint best = 0L;

        while (next_player(&cursor, &q) != 0)
            if (q->get_score() > best)
                best = q->get_score();
        if (p->get_score() < best / 10)
            return g_msg_sentient_q;
        return g_msg_sentient;
    }
    if (p->type_hidden == -2 && reveal == 0)
        return g_msg_unknown;
    return g_ai_types[p->computer_type - 1].name;
}

/* player_set_palette (3a16:18d0) */
void player_set_palette()
{
    int i;

    for (i = 0; i < 10; i++)
        set_vga_color(i + 110, g_player_colors[i].red, g_player_colors[i].green,
                      g_player_colors[i].blue);
    return;
}

/* count_living_teams (3a16:1915) */
int count_living_teams()
{
    int cursor;
    Player *p;
    int seen[10];
    int i, count;

    cursor = 0;
    count = 0;
    for (i = 0; i < cfg_maxplayers; i++)
        seen[i] = 0;
    while (next_living_player(&cursor, &p) != 0)
        if (seen[p->team] == 0) {
            count++;
            seen[p->team] = 1;
        }
    return count;
}

/* is_enemy (3a16:198d) */
int is_enemy(Player *a, Player *b)
{
    if (a->index == b->index)
        return 0;
    switch (cfg_team_mode) {
    case 0:
        return 1;
    case 1:
    case 2:
        return a->team != b->team;
    case 3:
        if (count_living_teams() == 1)
            return 1;
        return a->team != b->team;
    default:
        assert_failed("player.cpp", 565L);
    }
    return 0;
}

/* contrast_check_pixel (3a16:1a20) */
void contrast_check_pixel(int x, int y)
{
    int c;

    c = (*g_get_pixel)(x, y);
    if (c < 80)
        return;
    if ((g_shadow_palette[c][0] - g_current_player->red) * (g_shadow_palette[c][0] - g_current_player->red)
        + (g_shadow_palette[c][1] - g_current_player->green) * (g_shadow_palette[c][1] - g_current_player->green)
        + (g_shadow_palette[c][2] - g_current_player->blue) * (g_shadow_palette[c][2] - g_current_player->blue)
        <= 100)
        g_contrast_count++;
    return;
}

/* adjust_tank_contrast (3a16:1ad8): a darker tank in front of similar colours */
void adjust_tank_contrast()
{
    int i, changed;

    changed = 0;
    i = g_current_player->index;
    if (g_current_player->red != g_player_colors[i].red
        || g_current_player->green != g_player_colors[i].green
        || g_current_player->blue != g_player_colors[i].blue) {
        changed = 1;
        g_current_player->red = g_player_colors[i].red;
        g_current_player->green = g_player_colors[i].green;
        g_current_player->blue = g_player_colors[i].blue;
    }
    g_contrast_count = 0;
    walk_tank_outline(g_current_player, contrast_check_pixel);
    if (g_contrast_count > 15) {
        g_current_player->red = g_player_colors[i].red * 8 / 10;
        g_current_player->green = g_player_colors[i].green * 8 / 10;
        g_current_player->blue = g_player_colors[i].blue * 8 / 10;
        if (changed == 0)
            set_all_player_palettes();
    } else if (changed != 0)
        set_all_player_palettes();
    return;
}
