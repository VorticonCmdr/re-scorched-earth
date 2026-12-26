/* dirtcolumns.cpp -- falling-dirt column bookkeeping (Ghidra segment 262c).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v -vi dirtcolumns.cpp   (this module HAS the stack check -> -N on)
 *
 * g_dirt_columns (0xce18) is a far pointer to three far int arrays, one screen
 * width each (top row, sky row, column index), used by drop_dirt.  Functions
 * reconstructed so far: alloc_dirt_columns.
 */


int g_dirt_alloc_flag = 1;              /* 0xb26  */
int **g_dirt_columns;                   /* 0xce18 */
extern int   g_screen_right;    /* 0xef3e */
extern int   g_field_left;      /* 0xef42 */
extern int   g_field_right;     /* 0xef3c */
extern int   g_dirt_min_x;      /* 0x5174 */
extern int   g_dirt_max_x;      /* 0x5176 */
extern int   g_wall_type;       /* 0x5154 */
extern int   cfg_sound;        /* 0xef46 */
extern int   g_dirt_red;           /* 0xdd4c */
extern int   g_dirt_green;           /* 0xdd4e */
extern int   g_dirt_blue;           /* 0xdd50 */
extern int   cfg_suspend_dirt_inv; /* 0x5158 */
extern int   g_dirt_settling;   /* 0x50ec */

struct shield { char _pad[0x18]; int active; };

extern void  offset_to_screen(int x, int a, int r, int b, int *lo, int *hi);  /* 0x3dcc:00a1 */
extern void  mark_dirt_columns(int a, int b);
extern int   random_below(int n);        /* 0x2bf9:048b */
extern void  sound(int freq);    /* 0:a281 */
extern void  set_vga_color(int i, int r, int g, int b); /* 0x456b:0005 */
extern void  delay(int n);         /* 0:9af6 */
extern void  speaker_off(void);        /* 0x4571:0168 */
extern void  kb_poll_scan(void);      /* 0x21e6:0220 */
extern void  redraw_shields(void);    /* 0x262c:029f */
extern void  drop_dirt(void);   /* 0x1a1e:0107 */
extern void  draw_all_tanks(void); /* 0x3912:0465 */
extern int   next_player(int *state, struct shield **objptr); /* 0x2a16:1606 */
extern void  shield_prepare_dirt_fall(struct shield *obj);            /* 0x3191:06ca */

/* alloc_dirt_columns (262c:000c): allocate the three screen-width int arrays
 * that drop_dirt fills. */
void alloc_dirt_columns(void)
{
    g_dirt_alloc_flag = 0;
    g_dirt_columns = new int *[3];
    g_dirt_columns[0] = new int[g_screen_right];
    g_dirt_columns[1] = new int[g_screen_right];
    g_dirt_columns[2] = new int[g_screen_right];
}

/* mark_dirt_radius (262c:0078): mark the columns a circle of the given radius
 * around x touches so their dirt can fall; wraps across the field when the wall
 * type is 1 (wrap-around). */
void mark_dirt_radius(int x, int radius)
{
    int v2, v4, v6;

    offset_to_screen(x, 0, radius, 0, &v2, &v6);
    offset_to_screen(x, 0, -radius, 0, &v4, &v6);
    mark_dirt_columns(v4 - 1, v2 + 1);
    if (g_wall_type == 1)
        if (v4 < g_field_left || v2 > g_field_right)
            mark_dirt_columns(g_field_left, g_field_right);
    return;
}

/* mark_dirt_columns (262c:0104): widen the dirty column range [min,max] to
 * include [a,b], clipped to the playing field. */
void mark_dirt_columns(int a, int b)
{
    if (b < g_field_left || a > g_field_right)
        return;
    if (g_dirt_min_x > a)
        g_dirt_min_x = a;
    if (g_dirt_max_x < b)
        g_dirt_max_x = b;
    return;
}

/* earth_disrupter_hit (262c:013e): the Earth Disrupter weapon's screen effect --
 * flash palette index 0x50 through 100 steps of a cross-fade between the current
 * landscape colour and a bright tint, then restore the colour and redraw. */
void earth_disrupter_hit()
{
    int inv;
    register int i;
    register int v;

    if (g_dirt_alloc_flag != 0)
        alloc_dirt_columns();
    for (i = 0; i < 100; i++) {
        if (cfg_sound != 0)
            sound(random_below(100) * 100 + 1000);
        v = random_below(101);
        inv = 100 - v;
        set_vga_color(0x50,
                    (g_dirt_red * v) / 100 + (inv * 0x3f) / 100,
                    (g_dirt_green * v) / 100 + (inv * 0x3f) / 100,
                    (g_dirt_blue * v) / 100 + (inv * 0x3f) / 100);
        delay(2);
        if (cfg_sound != 0)
            speaker_off();
        kb_poll_scan();
    }
    set_vga_color(0x50, g_dirt_red, g_dirt_green, g_dirt_blue);
    redraw_shields();
    drop_dirt();
    draw_all_tanks();
    return;
}

/* settle_dirt (262c:0238): once per frame, maybe start a round of dirt
 * settling -- always when the config is 100%, otherwise at random with the
 * configured probability, provided a round is not already in progress. */
void settle_dirt()
{
    draw_all_tanks();
    if (cfg_suspend_dirt_inv == 0)
        return;
    if (g_dirt_alloc_flag != 0)
        alloc_dirt_columns();
    if (g_dirt_min_x > g_dirt_max_x)
        return;
    if (cfg_suspend_dirt_inv == 0x64 ||
        (g_dirt_settling == 0 && random_below(0x64) < cfg_suspend_dirt_inv)) {
        g_dirt_settling = 1;
        redraw_shields();
        drop_dirt();
        draw_all_tanks();
    }
    return;
}

/* redraw_shields (262c:029f): iterate the active shields and redraw each one
 * whose active flag (+0x18) is set. */
void redraw_shields()
{
    int state;
    struct shield *obj;

    state = 0;
    while (next_player(&state, &obj)) {
        if (obj->active != 0)
            shield_prepare_dirt_fall(obj);
    }
}
