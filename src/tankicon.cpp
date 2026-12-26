/* tankicon.cpp -- draw a tank icon (one colour, barrel at 45 deg) for the menus
 * (Ghidra segment 49d4).
 *
 *     BCC -c -ml -N -v -vi tankicon.cpp      (-N ON: stack-check prologue present)
 *
 * draw_tank_icon (49d4:0007, len 0x11a, myoff 0):
 *   Draw the body pixels of a tank shape in a single colour, then draw the
 *   barrel as a line from the turret base out at a fixed angle.  The body
 *   comes from g_tank_types[req->type].pixels: a run of (dx,dy,colour) byte
 *   triples terminated by a dx of 99; each pixel is plotted at
 *   (dx+x, dy+y) in the uniform colour.  The barrel tip is
 *   (base_x + cos(d)*len, base_y - sin(d)*len) and the line is drawn from the
 *   turret base to the tip.  d is a stored double (the 45-degree angle);
 *   its DGROUP offset is masked, so its value does not affect the code bytes.
 *
 *   sin (0:1204), cos (0:13d1) and the double->int conversion (ftol, 0:14df)
 *   are runtime calls (masked).  set_draw_color (3ea1:028f) and
 *   draw_line (3ea1:01b3) are far calls into another segment, so
 *   their targets are masked relocations (NOT far-call-opt).
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/TANKICON.OBJ TANKICON_TEXT 49d4:0007 0x11a 0x0
 */

#include <math.h>

/* g_tank_types: 6 records of 0x12 bytes; the pixel-triple run is a far char*
 * at offset 0 of each record (off 0x673e, seg 0x6740 for [0]). */
struct tankshape {
    char *name;             /* +0x00 */
    int  barrel_length;     /* +0x04 */
    int  turret_dx, turret_dy;      /* +0x06 */
    int  half_width, height;        /* +0x0a */
    signed char *pixels;    /* +0x0e : (dx,dy,colour) triples up to a dx of 99 */
};

/* the draw request passed in: the tank type and the turret geometry */
struct tankicon {
    int type;               /* +0x00 : index into g_tank_types */
    int barrel_len;         /* +0x02 : barrel length (pixels) */
    int base_x;             /* +0x04 : turret base x, before the x offset */
    int base_y;             /* +0x06 : turret base y, before the y offset */
};

extern int (*g_put_pixel)(...);                    /* 0xeef4 */
extern "C" void set_draw_color(...);                /* 3ea1:028f (colour) */
extern "C" int  draw_line(...);              /* 3ea1:01b3 (x1,y1,x2,y2) */

/* the pictures: dx, dy, colour (added to the tank's own) */
signed char g_pixels_dt[] = { /* 0x649c */
    -1,-4,0,  0,-4,0,  1,-4,0,  -3,-3,0,  -2,-3,0,  2,-3,0,
    3,-3,0,  -3,-2,0,  3,-2,0,  -4,-1,0,  4,-1,0,  -4,0,0,
    4,0,0,  -1,-3,1,  0,-3,1,  1,-3,1,  -2,-2,1,  2,-2,1,
    -3,-1,1,  3,-1,1,  -3,0,1,  3,0,1,  -1,-2,2,  0,-2,2,
    1,-2,2,  -2,-1,2,  2,-1,2,  -2,0,2,  2,0,2,  -1,0,3,
    0,0,3,  1,0,3,  0,-1,3,  -1,-1,3,  1,-1,3,
    99, 99, 99
};
signed char g_pixels_dvjt[] = { /* 0x6508 */
    -5,-1,0,  5,-1,0,  -5,-2,0,  -4,-2,0,  -3,-2,0,  -2,-2,0,
    5,-2,0,  4,-2,0,  3,-2,0,  2,-2,0,  -1,-2,1,  0,-2,1,
    1,-2,1,  -1,-3,2,  0,-3,2,  1,-3,2,  -4,0,7,  -3,0,7,
    -2,0,7,  -1,0,7,  0,0,7,  1,0,7,  2,0,7,  3,0,7,
    4,0,7,  -4,-1,7,  -2,-1,7,  0,-1,7,  2,-1,7,  4,-1,7,
    -3,-4,2,  -2,-4,2,  -1,-4,2,  0,-4,3,  1,-4,3,  2,-4,3,
    99, 99, 99
};
signed char g_pixels_dst[] = { /* 0x6577 */
    -5,-1,0,  5,-1,0,  -5,-2,0,  -4,-2,0,  -3,-2,0,  -2,-2,0,
    5,-2,0,  4,-2,0,  3,-2,0,  2,-2,0,  -1,-2,1,  0,-2,1,
    1,-2,1,  -4,0,7,  -3,0,7,  -2,0,7,  -1,0,7,  0,0,7,
    1,0,7,  2,0,7,  3,0,7,  4,0,7,  -4,-1,7,  -2,-1,7,
    0,-1,7,  2,-1,7,  4,-1,7,  -2,-3,2,  -3,-3,2,  -4,-4,2,
    -4,-5,2,
    99, 99, 99
};
signed char g_pixels_dst2[] = { /* 0x65d7 */
    -4,-1,0,  4,-1,0,  -4,-2,0,  -3,-2,0,  -2,-2,0,  -1,-2,0,
    0,-2,0,  1,-2,0,  2,-2,0,  3,-2,0,  4,-2,0,  -3,-3,1,
    -2,-3,1,  -1,-3,1,  0,-3,1,  1,-3,1,  2,-3,1,  3,-3,1,
    -3,0,7,  -2,0,7,  -1,0,7,  0,0,7,  1,0,7,  2,0,7,
    3,0,7,  -3,-1,7,  -1,-1,7,  1,-1,7,  3,-1,7,  -4,-3,2,
    -2,-4,2,  -1,-4,2,  -3,-5,2,  -3,-6,2,
    99, 99, 99
};
signed char g_pixels_dat[] = { /* 0x6640 */
    -4,0,0,  -3,0,0,  -2,0,0,  -1,0,0,  0,0,0,  1,0,0,
    2,0,0,  3,0,0,  4,0,0,  -4,-1,1,  -3,-1,1,  3,-1,1,
    4,-1,1,  -4,-2,2,  4,-2,2,  -1,-1,1,  0,-1,1,  1,-1,1,
    -1,-2,2,  0,-2,2,  1,-2,2,  -1,-3,2,  0,-3,2,  1,-3,2,
    99, 99, 99
};
signed char g_pixels_dh[] = { /* 0x668b */
    -3,0,0,  -2,0,0,  -2,-1,0,  -1,-1,0,  3,-1,0,  -1,-2,0,
    0,-2,0,  1,-2,0,  2,-2,0,  3,-2,0,  -1,-3,0,  -2,-4,0,
    0,0,7,  0,-1,7,  1,0,7,  2,0,7,  2,-1,7,
    99, 99, 99
};
signed char g_pixels_mt[] = { /* 0x66c1 */
    -4,-1,0,  4,-1,0,  -4,-2,0,  -3,-2,0,  -2,-2,0,  -1,-2,0,
    0,-2,0,  4,-2,0,  3,-2,0,  2,-2,0,  1,-2,0,  -3,-1,7,
    -1,-1,7,  1,-1,7,  3,-1,7,  -3,0,7,  -2,0,7,  -1,0,7,
    0,0,7,  1,0,7,  2,0,7,  3,0,7,  -4,-3,1,  -3,-3,1,
    -2,-3,1,  -1,-3,1,  0,-3,1,  2,-3,1,  1,-3,1,  -4,-4,2,
    -3,-4,2,  -2,-4,2,  -1,-4,2,  0,-4,2,  -3,-5,3,  -2,-5,3,
    99, 99, 99
};
struct tankshape g_tank_types[7] = {    /* 0x673e */
    { "DT", 8, 0, 0, 4, 5, g_pixels_dt },
    { "DAT", 7, 0, -4, 4, 4, g_pixels_dat },
    { "DST", 8, -3, -4, 5, 3, g_pixels_dst },
    { "DST2", 8, -2, -5, 4, 4, g_pixels_dst2 },
    { "DVJT", 5, 1, -5, 5, 5, g_pixels_dvjt },
    { "DH", 6, -1, -4, 3, 4, g_pixels_dh },
    { "MT", 6, -1, -5, 4, 5, g_pixels_mt }
};
int g_tank_type_count = 7;              /* 0x67ae */
int *g_barrel_pixels;                   /* 0xee5a: x, y, colour */
int g_barrel_pixel_count;               /* 0xee5e */
int (*g_outline_fn)(...);               /* 0xee60 */

draw_tank_icon(req, x, y, color)
struct tankicon far *req;
int x, y, color;
{
    int bx_coord;           /* [bp-2]  : barrel tip x */
    int by_coord;           /* [bp-4]  : barrel tip y */
    double d;               /* [bp-0xc]: barrel angle (45 deg), from DGROUP */
    signed char far *tp;           /* [bp-0x10]: walks the pixel-triple run */

    d = 45 * 0.017453293;
    tp = g_tank_types[req->type].pixels;
    while (*tp != 99) {
        (*g_put_pixel)(tp[0] + x, tp[1] + y, color);
        tp += 3;
    }
    set_draw_color(color);
    by_coord = (req->base_y + y) - sin(d) * req->barrel_len;
    bx_coord = (req->base_x + x) + cos(d) * req->barrel_len;
    return draw_line(req->base_x + x, req->base_y + y, bx_coord, by_coord);
}

struct player {
    int  type;              /* +0x00 */
    int  barrel_len;        /* +0x02 */
    int  base_x;            /* +0x04 : turret base, relative to the tank */
    int  base_y;            /* +0x06 */
    char _p08[6];
    int  x, y;              /* +0x0e */
    int  tip_x, tip_y;      /* +0x12 : end of the barrel */
    char _p16[4];
    int  color;             /* +0x1a */
    char _p1c[0x78];
    int  facing;            /* +0x94 : 1 or -1 (mirrored) */
    char _p96[0x0a];
    int  index;             /* +0xa0 */
};
struct pixel { int x, y, color; };


extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  g_walls_wrap;               /* 0x510e */
extern int  (*g_get_pixel)(...);           /* 0xeef8 */
extern "C" void walk_line(...);                /* 0x171b:0733 */
extern "C" void draw_sky_pixel(...);           /* 0x32c2:1519 */
void draw_tank_shape(signed char *shape, int color, struct player *p);

/* tank_pixels_add_barrel (49d4:0121): walk_line callback */
int tank_pixels_add_barrel(int x, int y)
{
    g_barrel_pixels[g_barrel_pixel_count * 3] = x;
    g_barrel_pixels[g_barrel_pixel_count * 3 + 1] = y;
    g_barrel_pixels[g_barrel_pixel_count * 3 + 2] = 4;
    g_barrel_pixel_count++;
    return 1;
}

/* tank_pixel_list (49d4:0177): the pixels of a tank, barrel first, relative to
 * its position.  Room for 20 barrel pixels; the caller frees the list. */
struct pixel *tank_pixel_list(struct player *p, int *count)
{
    signed char *shape;
    struct pixel *list, *q;
    int i;
    register int n;

    shape = g_tank_types[p->type].pixels;
    for (n = 0; *shape != 99; n++)
        shape += 3;
    n += 20;
    list = (struct pixel *)new int[n * 3];
    g_barrel_pixels = (int *)list;
    g_barrel_pixel_count = 0;
    walk_line(p->facing * p->base_x, p->base_y, p->tip_x - p->x, p->tip_y - p->y,
              tank_pixels_add_barrel);
    *count = n + g_barrel_pixel_count - 20;
    shape = g_tank_types[p->type].pixels;
    for (i = 0; n - 20 > i; i++) {
        (list + g_barrel_pixel_count + i)->x = shape[0];
        (list + g_barrel_pixel_count + i)->y = shape[1];
        (list + g_barrel_pixel_count + i)->color = shape[2];
        shape += 3;
    }
    if (p->facing == -1) {
        for (q = list + g_barrel_pixel_count; n > 20; n--) {
            q->x = -q->x;
            q++;
        }
    }
    n = *count;
    q = list;
    i = p->index * 8;
    for (; n > 0; n--, q++)
        q->color += i;
    return list;
}

/* draw_tank_body (49d4:0335) */
void draw_tank_body(struct player *p, int erase)
{
    register int color;

    if (erase != 0)
        color = 0x78;
    else
        color = p->color;
    draw_tank_shape(g_tank_types[p->type].pixels, color, p);
    return;
}

/* put_pixel_wrap (49d4:037b): g_put_pixel with wrap-around walls */
void put_pixel_wrap(register int x, register int y, int color)
{
    if (y < g_field_top || g_field_bottom < y)
        return;
    if (g_field_left <= x && x <= g_field_right)
        (*g_put_pixel)(x, y, color);
    else if (g_walls_wrap != 0) {
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
        (*g_put_pixel)(x, y, color);
    }
}

/* get_pixel_wrap (49d4:03f3): 255 outside */
int get_pixel_wrap(register int x, register int y)
{
    if (y < g_field_top || g_field_bottom < y)
        return 0xff;
    if (g_field_left <= x && x <= g_field_right)
        return (*g_get_pixel)(x, y);
    if (g_walls_wrap != 0) {
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
        return (*g_get_pixel)(x, y);
    }
    return 0xff;
}

/* draw_sky_pixel_wrap (49d4:0463) */
void draw_sky_pixel_wrap(register int x, register int y)
{
    if (y < g_field_top || g_field_bottom < y)
        return;
    if (g_field_left <= x && x <= g_field_right) {
        draw_sky_pixel(x, y);
        return;
    }
    if (g_walls_wrap != 0) {
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
        draw_sky_pixel(x, y);
    }
    return;
}

/* draw_tank_shape (49d4:04d9): colour 0x78 erases */
void draw_tank_shape(signed char *shape, int color, struct player *p)
{
    register int x, y;

    x = p->x;
    y = p->y;
    if (color == 0x78) {
        if (p->facing == 1) {
            while (*shape != 99) {
                draw_sky_pixel_wrap(shape[0] + x, shape[1] + y);
                shape += 3;
            }
        } else {
            while (*shape != 99) {
                draw_sky_pixel_wrap(x - shape[0], shape[1] + y);
                shape += 3;
            }
        }
    } else {
        if (p->facing == 1) {
            while (*shape != 99) {
                put_pixel_wrap(shape[0] + x, shape[1] + y, shape[2] + color);
                shape += 3;
            }
        } else {
            while (*shape != 99) {
                put_pixel_wrap(x - shape[0], shape[1] + y, shape[2] + color);
                shape += 3;
            }
        }
    }
    return;
}

/* outline_barrel_pixel (49d4:05e7): walk_line callback; the 4 neighbours */
int outline_barrel_pixel(register int x, register int y)
{
    (*g_outline_fn)(x - 1, y);
    (*g_outline_fn)(x + 1, y);
    (*g_outline_fn)(x, y - 1);
    (*g_outline_fn)(x, y + 1);
    return 1;
}

/* walk_tank_outline (49d4:0636): fn for the 4 neighbours of every tank pixel */
void walk_tank_outline(struct player *p, int (*fn)(...))
{
    signed char *shape;

    shape = g_tank_types[p->type].pixels;
    while (*shape != 99) {
        (*fn)(shape[0] * p->facing + p->x - 1, p->y + shape[1]);
        (*fn)(shape[0] * p->facing + p->x + 1, p->y + shape[1]);
        (*fn)(shape[0] * p->facing + p->x, p->y + shape[1] + 1);
        (*fn)(shape[0] * p->facing + p->x, p->y + shape[1] - 1);
        shape += 3;
    }
    g_outline_fn = fn;
    walk_line(p->facing * p->base_x + p->x, p->y + p->base_y, p->tip_x, p->tip_y,
              outline_barrel_pixel);
}
