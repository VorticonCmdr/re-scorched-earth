/* dirtcolumns.c -- falling-dirt column bookkeeping (Ghidra segment 262c).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v dirtcolumns.c   (this module HAS the stack check -> -N on)
 *
 * g_dirt_columns (0xce18) is a far pointer to three far int arrays, one screen
 * width each (top row, sky row, column index), used by drop_dirt.  Functions
 * reconstructed so far: alloc_dirt_columns.
 */

extern int **g_dirt_columns;   /* 0xce18 */
extern int   g_dirt_alloc_flag; /* 0xb26  */
extern int   g_screen_width;    /* 0xef3e */
extern int   g_field_left;      /* 0xef42 */
extern int   g_field_right;     /* 0xef3c */
extern int   g_dirt_min_x;      /* 0x5174 */
extern int   g_dirt_max_x;      /* 0x5176 */
extern int   g_wall_type;       /* 0x5154 */
extern int   g_sound_on;        /* 0xef46 */
extern int   g_pal_r;           /* 0xdd4c */
extern int   g_pal_g;           /* 0xdd4e */
extern int   g_pal_b;           /* 0xdd50 */
extern int   g_falling_dirt_cfg; /* 0x5158 */
extern int   g_dirt_settling;   /* 0x50ec */

struct shield { char _pad[0x18]; int active; };

extern void *malloc(unsigned size);
extern void  compute_arc(int x, int a, int r, int b, int *lo, int *hi);  /* 0x3dcc:00a1 */
extern void  mark_dirt_columns(int a, int b);
extern int   game_rand(int n);        /* 0x2bf9:048b */
extern void  sound_tone(int freq);    /* 0:a281 */
extern void  set_dac_rgb(int i, int r, int g, int b); /* 0x456b:0005 */
extern void  vga_wait(int n);         /* 0:9af6 */
extern void  sound_stop(void);        /* 0x4571:0168 */
extern void  wait_retrace(void);      /* 0x21e6:0220 */
extern void  redraw_shields(void);    /* 0x262c:029f */
extern void  reset_dirt_scan(void);   /* 0x1a1e:0107 */
extern void  recolor_landscape(void); /* 0x3912:0465 */
extern int   iter_shields(int *state, struct shield **objptr); /* 0x2a16:1606 */
extern void  redraw_one_shield(struct shield *obj);            /* 0x3191:06ca */

/* alloc_dirt_columns (262c:000c): allocate the three screen-width int arrays
 * that drop_dirt fills. */
void alloc_dirt_columns(void)
{
    g_dirt_alloc_flag = 0;
    g_dirt_columns = malloc(0xc);
    g_dirt_columns[0] = malloc(g_screen_width * 2);
    g_dirt_columns[1] = malloc(g_screen_width * 2);
    g_dirt_columns[2] = malloc(g_screen_width * 2);
}

/* mark_dirt_radius (262c:0078): mark the columns a circle of the given radius
 * around x touches so their dirt can fall; wraps across the field when the wall
 * type is 1 (wrap-around). */
void mark_dirt_radius(x, radius)
int x, radius;
{
    int v2, v4, v6;

    compute_arc(x, 0, radius, 0, &v2, &v6);
    compute_arc(x, 0, -radius, 0, &v4, &v6);
    mark_dirt_columns(v4 - 1, v2 + 1);
    if (g_wall_type == 1)
        if (v4 < g_field_left || v2 > g_field_right)
            mark_dirt_columns(g_field_right, g_field_left);
    return;
}

/* mark_dirt_columns (262c:0104): widen the dirty column range [min,max] to
 * include [a,b], clipped to the playing field. */
void mark_dirt_columns(a, b)
int a, b;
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
        if (g_sound_on != 0)
            sound_tone(game_rand(100) * 100 + 1000);
        v = game_rand(101);
        inv = 100 - v;
        set_dac_rgb(0x50,
                    (g_pal_r * v) / 100 + (inv * 0x3f) / 100,
                    (g_pal_g * v) / 100 + (inv * 0x3f) / 100,
                    (g_pal_b * v) / 100 + (inv * 0x3f) / 100);
        vga_wait(2);
        if (g_sound_on != 0)
            sound_stop();
        wait_retrace();
    }
    set_dac_rgb(0x50, g_pal_r, g_pal_g, g_pal_b);
    redraw_shields();
    reset_dirt_scan();
    return recolor_landscape();
}

/* settle_dirt (262c:0238): once per frame, maybe start a round of dirt
 * settling -- always when the config is 100%, otherwise at random with the
 * configured probability, provided a round is not already in progress. */
void settle_dirt()
{
    recolor_landscape();
    if (g_falling_dirt_cfg == 0)
        return;
    if (g_dirt_alloc_flag != 0)
        alloc_dirt_columns();
    if (g_dirt_min_x > g_dirt_max_x)
        return;
    if (g_falling_dirt_cfg == 0x64 ||
        (g_dirt_settling == 0 && game_rand(0x64) < g_falling_dirt_cfg)) {
        g_dirt_settling = 1;
        redraw_shields();
        reset_dirt_scan();
        recolor_landscape();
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
    while (iter_shields(&state, &obj)) {
        if (obj->active != 0)
            redraw_one_shield(obj);
    }
}

/* bit_width (262c:02e5): number of bits needed to hold x, i.e. how many right
 * shifts reduce it to zero.  A leaf helper used by the distance/magnitude
 * lookup that follows it. */
unsigned bit_width(x)
unsigned x;
{
    unsigned n;

    n = 0;
    while (x) {
        x >>= 1;
        n++;
    }
    return n;
}
