/* uidisc.c -- circles and discs for menu elements, no wrap-around (4dcc).
 *
 *     BCC -c -ml -v uidisc.c           (-N OFF)
 *
 * A "disc ring" is the part of a growing disc that does not have a colour in
 * the range low..high yet.
 */
#include <math.h>

union fixed { long l; struct { unsigned lo; int hi; } p; };

extern double g_pixel_aspect;           /* 0x6e5a */
extern unsigned g_aspect_scale_x;       /* 0xef34: 0 = 1.0, else 16 bits after the point */
extern unsigned g_aspect_scale_y;       /* 0xef36 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_put_pixel)();           /* 0xeef4 */
int  g_ui_ring_low;                     /* 0xee94 */
int  g_ui_ring_high;                    /* 0xee96 */
void (*g_ui_pixel_fn)();                /* 0xee98 */
int  g_ui_center_x;                     /* 0xee9c */
int  g_ui_center_y;                     /* 0xee9e */
int  g_ui_disc_color;                   /* 0xeea0 */
void ui_offset_to_screen(), ui_walk_disc();

/* ui_disc_put_pixel (4dcc:0003): callback */
void ui_disc_put_pixel(x, y)
int x, y;
{
    (*g_put_pixel)(x, y, g_ui_disc_color);
}

/* set_pixel_aspect (4dcc:0019) */
void set_pixel_aspect(aspect)
double aspect;
{
    g_pixel_aspect = aspect;
    g_aspect_scale_x = 0;
    g_aspect_scale_y = 0;
    aspect = fabs(aspect);
    if (aspect != 1.0) {
        if (aspect > 1.0)
            g_aspect_scale_y = 65536.0 / aspect;
        else
            g_aspect_scale_x = 65536.0 * aspect;
    }
    return;
}

/* offset_to_screen (4dcc:00a1): point plus offset */
void offset_to_screen(cx, cy, dx, dy, x, y)
int cx, cy, dx, dy;
int *x, *y;
{
    g_ui_center_x = cx;
    g_ui_center_y = cy;
    ui_offset_to_screen(dx, dy, x, y);
    return;
}

/* ui_offset_to_screen (4dcc:00ce) */
void ui_offset_to_screen(dx, dy, x, y)
int dx, dy;
int *x, *y;
{
    if (g_aspect_scale_x == 0) {
        if (g_aspect_scale_y == 0) {
            *x = dx + g_ui_center_x;
            *y = dy + g_ui_center_y;
        } else {
            *x = dx + g_ui_center_x;
            *y = (int)((long)dy * g_aspect_scale_y >> 16) + g_ui_center_y;
        }
    } else {
        *x = (int)((long)dx * g_aspect_scale_x >> 16) + g_ui_center_x;
        *y = dy + g_ui_center_y;
    }
    return;
}

/* ui_distance_squared (4dcc:0157): nothing calls it */
double ui_distance_squared(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int dx, dy;

    dx = x2 - x1;
    if (dx < 0)
        dx = -dx;
    dy = y2 - y1;
    if (dy < 0)
        dy = -dy;
    if (g_aspect_scale_x == 0) {
        if (g_aspect_scale_y != 0)
            dy = (double)((long)dy << 16) / g_aspect_scale_y;
    } else
        dx = (double)((long)dx << 16) / g_aspect_scale_x;
    return (double)dx * dx + (double)dy * dy;
}

/* ui_ring_point (4dcc:0206) */
void ui_ring_point(dx, dy)
int dx, dy;
{
    int x, y;

    ui_offset_to_screen(dx, dy, &x, &y);
    if (y < g_field_top || y > g_field_bottom)
        return;
    if (x < g_field_left || x > g_field_right)
        return;
    (*g_ui_pixel_fn)(x, y);
    return;
}

/* ui_ring_octants (4dcc:025a) */
void ui_ring_octants(x, y)
int x, y;
{
    ui_ring_point(x, y);
    ui_ring_point(-x, y);
    ui_ring_point(x, -y);
    ui_ring_point(-x, -y);
    ui_ring_point(y, x);
    ui_ring_point(-y, x);
    ui_ring_point(y, -x);
    ui_ring_point(-y, -x);
}

/* ui_walk_ring (4dcc:02d1): circle line */
void ui_walk_ring(cx, cy, radius, plot)
int cx, cy, radius;
void (*plot)();
{
    int x, y, d;

    g_ui_center_x = cx;
    g_ui_center_y = cy;
    g_ui_pixel_fn = plot;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            ui_ring_octants(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    ui_ring_octants(x >> 1, (y + 1) >> 1);
}

/* ui_draw_ring (4dcc:034a) */
void ui_draw_ring(cx, cy, radius, color)
int cx, cy, radius, color;
{
    g_ui_disc_color = color;
    ui_walk_ring(cx, cy, radius, ui_disc_put_pixel);
}

/* ui_draw_disc (4dcc:036b) */
void ui_draw_disc(cx, cy, radius, color)
int cx, cy, radius, color;
{
    g_ui_disc_color = color;
    ui_walk_disc(cx, cy, radius, ui_disc_put_pixel);
}

/* ui_disc_ring_row (4dcc:038d): from both ends to the old disc */
void ui_disc_ring_row(x, y)
int x, y;
{
    int left, right, sy;
    int c;

    ui_offset_to_screen(x, y, &right, &sy);
    ui_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        c = (*g_get_pixel)(left, sy);
        if (c < g_ui_ring_low || g_ui_ring_high < c) {
            (*g_put_pixel)(left, sy, g_ui_disc_color);
            left++;
        } else
            break;
    }
    while (right >= left) {
        c = (*g_get_pixel)(right, sy);
        if (c < g_ui_ring_low || g_ui_ring_high < c) {
            (*g_put_pixel)(right, sy, g_ui_disc_color);
            right--;
        } else
            break;
    }
    return;
}

/* ui_disc_ring_rows (4dcc:048c): the 4 mirrored rows */
void ui_disc_ring_rows(x, y)
int x, y;
{
    ui_disc_ring_row(x, y);
    ui_disc_ring_row(x, -y);
    ui_disc_ring_row(y, x);
    ui_disc_ring_row(y, -x);
}

/* ui_draw_disc_ring (4dcc:04c7): nothing calls it */
void ui_draw_disc_ring(cx, cy, radius, low, high, color)
int cx, cy, radius, low, high, color;
{
    int x, y, d;

    g_ui_disc_color = color;
    g_ui_center_x = cx;
    g_ui_center_y = cy;
    g_ui_ring_low = low;
    g_ui_ring_high = high;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            ui_disc_ring_rows(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    ui_disc_ring_rows(x >> 1, (y + 1) >> 1);
}

/* ui_disc_ring_row_fn (4dcc:0545): the same with a callback */
void ui_disc_ring_row_fn(x, y)
int x, y;
{
    int left, right, sy;
    int c;

    ui_offset_to_screen(x, y, &right, &sy);
    ui_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        c = (*g_get_pixel)(left, sy);
        if (c < g_ui_ring_low || c > g_ui_ring_high) {
            (*g_ui_pixel_fn)(left, sy);
            left++;
        } else
            break;
    }
    while (right >= left) {
        c = (*g_get_pixel)(right, sy);
        if (c < g_ui_ring_low || c > g_ui_ring_high) {
            (*g_ui_pixel_fn)(right, sy);
            right--;
        } else
            break;
    }
    return;
}

/* ui_disc_ring_rows_fn (4dcc:063c): the 4 mirrored rows */
void ui_disc_ring_rows_fn(x, y)
int x, y;
{
    ui_disc_ring_row_fn(x, y);
    ui_disc_ring_row_fn(x, -y);
    ui_disc_ring_row_fn(y, x);
    ui_disc_ring_row_fn(y, -x);
}

/* ui_walk_disc_ring (4dcc:0677): nothing calls it */
void ui_walk_disc_ring(cx, cy, radius, low, high, plot)
int cx, cy, radius, low, high;
void (*plot)();
{
    int x, y, d;

    g_ui_center_x = cx;
    g_ui_center_y = cy;
    g_ui_pixel_fn = plot;
    g_ui_ring_low = low;
    g_ui_ring_high = high;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            ui_disc_ring_rows_fn(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    ui_disc_ring_rows_fn(x >> 1, (y + 1) >> 1);
}

/* ui_disc_row_fn (4dcc:06fc): every pixel of a row */
void ui_disc_row_fn(x, y)
int x, y;
{
    int left, right, sy;

    ui_offset_to_screen(x, y, &right, &sy);
    ui_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        (*g_ui_pixel_fn)(left, sy);
        left++;
    }
    return;
}

/* ui_disc_rows_fn (4dcc:0798): the 4 mirrored rows */
void ui_disc_rows_fn(x, y)
int x, y;
{
    ui_disc_row_fn(x, y);
    ui_disc_row_fn(x, -y);
    ui_disc_row_fn(y, x);
    ui_disc_row_fn(y, -x);
}

/* ui_walk_disc (4dcc:07d3): every pixel of a disc, some more than once */
void ui_walk_disc(cx, cy, radius, plot)
int cx, cy, radius;
void (*plot)();
{
    int x, y, d;

    g_ui_center_x = cx;
    g_ui_center_y = cy;
    g_ui_pixel_fn = plot;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            ui_disc_rows_fn(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    ui_disc_rows_fn(x >> 1, (y + 1) >> 1);
}
