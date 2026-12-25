/* flame.c -- the flame/fire walk_disc callback (Ghidra segment 2d4f).
 *
 *     BCC -c -ml -N -v flame.c         (-N on)
 *
 * flame_pixel (2d4f:0005): a walk_disc callback painting one pixel of a
 * flame effect: over fire-coloured pixels it lays the flame colour; over
 * dirt it lays a random dirt shade.
 */

extern int (*g_get_pixel)();            /* 0xeef8 (signed int here: jl/jge) */
extern int (*g_put_pixel)();            /* 0xeef4 */
extern int g_flame_color;               /* 0xcf5e */
extern int random_below();              /* 0x2bf9:048b */

flame_pixel(x, y)
int x, y;
{
    int c;

    c = (*g_get_pixel)(x, y);
    if (c >= 0x69 && c < 0xc8)
        (*g_put_pixel)(x, y, g_flame_color);
    else if ((c >= 0x50 && c <= 0x68) != 0)
        (*g_put_pixel)(x, y, random_below(5) + 0x51);
    return;
}

extern int  g_dirt_red, g_dirt_green, g_dirt_blue;      /* 0xdd4c */
extern void (*g_palette_set_entry)();   /* 0xef08 */
extern void (*g_palette_upload)();      /* 0xeefc */
extern void (*g_palette_rotate)();      /* 0xef04 */
extern void walk_disc();                /* 0x3c70:09ca */
extern void beep();                     /* 0x4571:0007 */
extern void delay();                    /* 0:9af6 */
extern int  kb_poll_scan();             /* 0x21e6:0220 */
extern void draw_sky_pixel();           /* 0x32c2:1519 */

/* set_scorched_dirt_palette (2d4f:0073): 5 dark shades of the dirt colour */
void set_scorched_dirt_palette()
{
    register int i;

    for (i = 0; i < 5; i++)
        (*g_palette_set_entry)(i, (i + 1) * g_dirt_red / 6, (i + 1) * g_dirt_green / 6,
                               (i + 1) * g_dirt_blue / 6);
    (*g_palette_upload)(0x51, 5);
}

/* set_flame_palette (2d4f:00cc): 10 reds, 10 oranges, 10 yellows */
void set_flame_palette()
{
    register int i;

    set_scorched_dirt_palette();
    for (i = 0; i < 10; i++) {
        (*g_palette_set_entry)(i, i * 2 + 43, i + 10, i + 10);
        (*g_palette_set_entry)(i + 10, i * 2 + 43, i * 2 + 10, i + 10);
        (*g_palette_set_entry)(i + 20, i * 2 + 43, i * 2 + 43, i + 10);
    }
    (*g_palette_upload)(0xaa, 30);
}

/* draw_flame (2d4f:014e): one flame, wandering sideways as it rises */
void draw_flame(x, y)
int x, y;
{
    register int i, height;

    height = random_below(10) + 5;
    for (i = 0; i < height; i++) {
        g_flame_color = 0xc7;
        walk_disc(x, y - i * 2, (height - i) >> 1, flame_pixel);
        beep(random_below(50), 0);
        if (height - i > 2) {
            g_flame_color = 0xbd;
            walk_disc(x, y - i * 2, (height - i - 2) >> 1, flame_pixel);
            beep(random_below(50), 0);
            if (height - i > 4) {
                g_flame_color = 0xb3;
                walk_disc(x, y - i * 2, (height - i - 4) >> 1, flame_pixel);
                beep(random_below(50), 0);
            }
        }
        x += random_below(5) - 2;
    }
    return;
}

/* death_flames (2d4f:0258): six flames, a flicker, then restore the sky */
void death_flames(tx, ty)
int tx, ty;
{
    int x, y, n;
    int left, right, top, bottom;
    register int i, j;

    left = top = 1000;
    right = bottom = 0;
    set_flame_palette();
    for (j = 0; j < 6; j++) {
        kb_poll_scan();
        x = random_below(11) + tx - 5;
        y = ty;
        n = random_below(10) + 10;
        for (i = 0; i < n; i++) {
            g_flame_color = 0xc7;
            walk_disc(x, y - i * 2, (n - i) >> 1, flame_pixel);
            beep(random_below(50), 0);
            if (n - i > 2) {
                g_flame_color = 0xbd;
                walk_disc(x, y - i * 2, (n - i - 2) >> 1, flame_pixel);
                beep(random_below(50), 0);
                if (n - i > 4) {
                    g_flame_color = 0xb3;
                    walk_disc(x, y - i * 2, (n - i - 4) >> 1, flame_pixel);
                    beep(random_below(50), 0);
                }
            }
            x += random_below(5) - 2;
            delay(2);
        }
    }
    for (j = 0; j < 50; j++) {
        (*g_palette_rotate)(0xaa, 30);
        delay(5);
        kb_poll_scan();
        beep(random_below(50), 0);
    }
    left = x - 40;
    right = x + 40;
    top = y - 40;
    bottom = y + 20;
    for (i = top; i <= bottom; i++)
        for (j = left; j <= right; j++) {
            n = (*g_get_pixel)(j, i);
            if (n >= 0xaa)
                draw_sky_pixel(j, i);
        }
    return;
}

struct land { char _p[8]; int left_to_right; };     /* +0x08 */

extern double *g_fractal;               /* 0xcf60 */
extern double pow();                    /* 0:1077 */
extern double random_unit();            /* 0x2bf9:00f7 */
extern void set_new_handler();          /* 0:1c2c */
extern void out_of_memory();            /* 0x3ed0:0454 */
extern double *buf_alloc();             /* 0:1e97 */
extern void buf_free();                 /* 0:164f */
extern void draw_land_column();         /* 0x223a:0980 */
void fractal_init(), fractal_subdivide();

/* land_draw_fractal (2d4f:043e): a height line of 2^n points, scaled to the
 * width of the field */
void land_draw_fractal(land, x1, y1, x2, y2)
struct land *land;
int x1, y1, x2, y2;
{
    int k, points, step, levels, middle, range;
    double t;
    register int x;

    middle = (y1 + y2) / 2;
    range = middle / 4;
    levels = 6 - random_below(3);
    points = pow(2.0, (double)levels);
    set_new_handler(0L);
    g_fractal = buf_alloc(points * sizeof(double));
    set_new_handler(out_of_memory);
    fractal_init(middle, middle, levels, random_unit(), (double)random_below(range));
    k = 0;
    step = (x2 - x1 + 1) / points + 1;
    if (land->left_to_right == 1) {
        for (x = x1; x <= x2; x++) {
            k = (x - x1) / step;
            t = (double)((x - x1) % step) / step;
            draw_land_column(land, x, (int)(g_fractal[k] * (1.0 - t) + g_fractal[k + 1] * t));
        }
    } else {
        for (x = x2; x >= x1; x--) {
            k = (x - x1) / step;
            t = (double)((x - x1) % step) / step;
            draw_land_column(land, x, (int)(g_fractal[k] * (1.0 - t) + g_fractal[k + 1] * t));
        }
    }
    buf_free(g_fractal);
    return;
}

/* fractal_init (2d4f:0645) */
void fractal_init(first, last, levels, rough, range)
int first, last, levels;
double rough, range;
{
    double ratio, scale;
    register int lo, hi;

    lo = 0;
    hi = pow(2.0, (double)levels) - 1.0;
    g_fractal[lo] = first;
    g_fractal[hi] = last;
    ratio = 1.0 / pow(2.0, rough);
    scale = range * ratio;
    fractal_subdivide(lo, hi, scale, ratio);
}

/* fractal_subdivide (2d4f:071d) */
void fractal_subdivide(lo, hi, scale, ratio)
int lo, hi;
double scale, ratio;
{
    double next;
    register int mid;

    mid = (lo + hi) >> 1;
    if (lo < mid && mid < hi) {
        g_fractal[mid] = (random_below(17) - 8.0) / 8.0 * scale
                         + (g_fractal[lo] + g_fractal[hi]) / 2.0;
        next = scale * ratio;
        fractal_subdivide(lo, mid, next, ratio);
        fractal_subdivide(mid, hi, next, ratio);
    }
}
