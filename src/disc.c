/* disc.c -- circles and discs for shields and blasts (Ghidra segment 4c70).
 *
 *     BCC -c -ml -N -v disc.c
 *
 * The same as uidisc.c, but with wrap-around walls.
 */

extern unsigned g_aspect_scale_x;       /* 0xef34: 0 = 1.0, else 16 bits after the point */
extern unsigned g_aspect_scale_y;       /* 0xef36 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  g_walls_wrap;               /* 0x510e */
extern int  g_wall_type;                /* 0x5154 */
extern int  (*g_get_pixel)();           /* 0xeef8 */
extern void (*g_put_pixel)();           /* 0xeef4 */
extern void draw_dirt_pixel();          /* 0x223a:0c20 */
int  g_distance_wrapped = 0;            /* 0x683a */
int  g_disc_ring_low;                   /* 0xee7e */
int  g_disc_ring_high;                  /* 0xee80 */
void (*g_disc_pixel_fn)();              /* 0xee82 */
int  g_disc_center_x;                   /* 0xee86 */
int  g_disc_center_y;                   /* 0xee88 */
int  g_disc_color;                      /* 0xee8a */
void disc_offset_to_screen(), walk_disc();

/* disc_put_pixel (4c70:000a): callback */
void disc_put_pixel(x, y)
int x, y;
{
    (*g_put_pixel)(x, y, g_disc_color);
}

/* distance_squared (4c70:002b).  The flag that stops the recursion is never
 * cleared here, so the shorter way round the edge is only tried once */
double distance_squared(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    double d;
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
    d = (double)dx * dx + (double)dy * dy;
    if (g_wall_type == 1 && g_distance_wrapped == 0) {
        double d2;

        g_distance_wrapped = 1;
        if (x1 < x2)
            d2 = distance_squared(g_field_right - g_field_left + x1, y1, x2, y2);
        else
            d2 = distance_squared(x1, y1, g_field_right - g_field_left + x2, y2);
        if (d2 < d)
            return d2;
    }
    return d;
}

/* ring_point (4c70:015c) */
void ring_point(dx, dy)
int dx, dy;
{
    int x, y;

    disc_offset_to_screen(dx, dy, &x, &y);
    if (y < g_field_top || y > g_field_bottom)
        return;
    if (x < g_field_left || x > g_field_right) {
        if (g_walls_wrap == 0)
            return;
        if (x < g_field_left)
            x = g_field_right - (g_field_left - x - 1);
        else
            x = x - g_field_right + g_field_left - 1;
    }
    (*g_disc_pixel_fn)(x, y);
    return;
}

/* ring_octants (4c70:01ed) */
void ring_octants(x, y)
int x, y;
{
    ring_point(x, y);
    ring_point(-x, y);
    ring_point(x, -y);
    ring_point(-x, -y);
    ring_point(y, x);
    ring_point(-y, x);
    ring_point(y, -x);
    ring_point(-y, -x);
}

/* walk_ring (4c70:026f): circle line */
void walk_ring(cx, cy, radius, plot)
int cx, cy, radius;
void (*plot)();
{
    int x, y, d;

    g_disc_center_x = cx;
    g_disc_center_y = cy;
    g_disc_pixel_fn = plot;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            ring_octants(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    ring_octants(x >> 1, (y + 1) >> 1);
}

/* draw_ring_colored (4c70:02f3) */
void draw_ring_colored(cx, cy, radius, color)
int cx, cy, radius, color;
{
    g_disc_color = color;
    walk_ring(cx, cy, radius, disc_put_pixel);
}

/* draw_disc_colored (4c70:031f) */
void draw_disc_colored(cx, cy, radius, color)
int cx, cy, radius, color;
{
    g_disc_color = color;
    walk_disc(cx, cy, radius, disc_put_pixel);
}

/* disc_ring_row (4c70:034c): from both ends to the old disc */
void disc_ring_row(x, y)
int x, y;
{
    int left, right, sy;
    int i, c;

    disc_offset_to_screen(x, y, &right, &sy);
    disc_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        if (g_walls_wrap != 0) {
            for (i = g_field_right - (g_field_left - left - 1); i <= g_field_right; i++) {
                c = (*g_get_pixel)(i, sy);
                if (c < g_disc_ring_low || c > g_disc_ring_high) {
                    if (g_disc_color == 0x50)
                        draw_dirt_pixel(i, sy);
                    else
                        (*g_put_pixel)(i, sy, g_disc_color);
                } else
                    i = g_field_right;
            }
        }
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        if (g_walls_wrap != 0) {
            for (i = right - g_field_right + g_field_left - 1; i >= g_field_left; i--) {
                c = (*g_get_pixel)(i, sy);
                if (c < g_disc_ring_low || c > g_disc_ring_high) {
                    if (g_disc_color == 0x50)
                        draw_dirt_pixel(i, sy);
                    else
                        (*g_put_pixel)(i, sy, g_disc_color);
                } else
                    i = g_field_left;
            }
        }
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        c = (*g_get_pixel)(left, sy);
        if (c < g_disc_ring_low || g_disc_ring_high < c) {
            if (g_disc_color == 0x50)
                draw_dirt_pixel(left, sy);
            else
                (*g_put_pixel)(left, sy, g_disc_color);
            left++;
        } else
            break;
    }
    while (right >= left) {
        c = (*g_get_pixel)(right, sy);
        if (c < g_disc_ring_low || g_disc_ring_high < c) {
            if (g_disc_color == 0x50)
                draw_dirt_pixel(right, sy);
            else
                (*g_put_pixel)(right, sy, g_disc_color);
            right--;
        } else
            break;
    }
    return;
}

/* disc_ring_rows (4c70:054a): the 4 mirrored rows */
void disc_ring_rows(x, y)
int x, y;
{
    disc_ring_row(x, y);
    disc_ring_row(x, -y);
    disc_ring_row(y, x);
    disc_ring_row(y, -x);
}

/* draw_disc_ring (4c70:0590) */
void draw_disc_ring(cx, cy, radius, low, high, color)
int cx, cy, radius, low, high, color;
{
    int x, y, d;

    g_disc_color = color;
    g_disc_center_x = cx;
    g_disc_center_y = cy;
    g_disc_ring_low = low;
    g_disc_ring_high = high;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            disc_ring_rows(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    disc_ring_rows(x >> 1, (y + 1) >> 1);
    return;
}

/* disc_ring_row_fn (4c70:061b): the same with a callback */
void disc_ring_row_fn(x, y)
int x, y;
{
    int left, right, sy;
    int i, c;

    disc_offset_to_screen(x, y, &right, &sy);
    disc_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        if (g_walls_wrap != 0) {
            for (i = g_field_right - (g_field_left - left - 1); i <= g_field_right; i++) {
                c = (*g_get_pixel)(i, sy);
                if (c < g_disc_ring_low || c > g_disc_ring_high) {
                    (*g_disc_pixel_fn)(i, sy);
                } else
                    i = g_field_right;
            }
        }
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        if (g_walls_wrap != 0) {
            for (i = right - g_field_right + g_field_left - 1; i >= g_field_left; i--) {
                c = (*g_get_pixel)(i, sy);
                if (c < g_disc_ring_low || c > g_disc_ring_high) {
                    (*g_disc_pixel_fn)(i, sy);
                } else
                    i = g_field_left;
            }
        }
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        c = (*g_get_pixel)(left, sy);
        if (c < g_disc_ring_low || c > g_disc_ring_high) {
            (*g_disc_pixel_fn)(left, sy);
            left++;
        } else
            break;
    }
    while (right >= left) {
        c = (*g_get_pixel)(right, sy);
        if (c < g_disc_ring_low || c > g_disc_ring_high) {
            (*g_disc_pixel_fn)(right, sy);
            right--;
        } else
            break;
    }
    return;
}

/* disc_ring_rows_fn (4c70:07b0): the 4 mirrored rows */
void disc_ring_rows_fn(x, y)
int x, y;
{
    disc_ring_row_fn(x, y);
    disc_ring_row_fn(x, -y);
    disc_ring_row_fn(y, x);
    disc_ring_row_fn(y, -x);
}

/* walk_disc_ring (4c70:07f6) */
void walk_disc_ring(cx, cy, radius, low, high, plot)
int cx, cy, radius, low, high;
void (*plot)();
{
    int x, y, d;

    g_disc_center_x = cx;
    g_disc_center_y = cy;
    g_disc_pixel_fn = plot;
    g_disc_ring_low = low;
    g_disc_ring_high = high;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            disc_ring_rows_fn(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    disc_ring_rows_fn(x >> 1, (y + 1) >> 1);
}

/* disc_row_fn (4c70:0886): every pixel of a row */
void disc_row_fn(x, y)
int x, y;
{
    int left, right, sy;
    int i;

    disc_offset_to_screen(x, y, &right, &sy);
    disc_offset_to_screen(-x, y, &left, &sy);
    if (sy < g_field_top || sy > g_field_bottom)
        return;
    if (left < g_field_left) {
        if (g_walls_wrap != 0) {
            for (i = g_field_right - (g_field_left - left - 1); i <= g_field_right; i++) {
                (*g_disc_pixel_fn)(i, sy);
            }
        }
        left = g_field_left;
        if (left > right)
            return;
    }
    if (right > g_field_right) {
        if (g_walls_wrap != 0) {
            for (i = right - g_field_right + g_field_left - 1; i >= g_field_left; i--) {
                (*g_disc_pixel_fn)(i, sy);
            }
        }
        right = g_field_right;
        if (left > right)
            return;
    }
    while (left <= right) {
        (*g_disc_pixel_fn)(left, sy);
        left++;
    }
    return;
}

/* disc_rows_fn (4c70:0984): the 4 mirrored rows */
void disc_rows_fn(x, y)
int x, y;
{
    disc_row_fn(x, y);
    disc_row_fn(x, -y);
    disc_row_fn(y, x);
    disc_row_fn(y, -x);
}

/* walk_disc (4c70:09ca): every pixel of a disc, some more than once */
void walk_disc(cx, cy, radius, plot)
int cx, cy, radius;
void (*plot)();
{
    int x, y, d;

    g_disc_center_x = cx;
    g_disc_center_y = cy;
    g_disc_pixel_fn = plot;
    x = 0;
    y = radius * 2;
    d = 0;
    while (x <= y) {
        if ((x & 1) == 0)
            disc_rows_fn(x >> 1, (y + 1) >> 1);
        d += x * 2 + 1;
        x++;
        if (d > 0) {
            d -= y * 2 - 1;
            y--;
        }
    }
    disc_rows_fn(x >> 1, (y + 1) >> 1);
}

/* disc_offset_to_screen (4c70:0a4e) */
void disc_offset_to_screen(dx, dy, x, y)
int dx, dy;
int *x, *y;
{
    if (g_aspect_scale_x == 0) {
        if (g_aspect_scale_y == 0) {
            *x = dx + g_disc_center_x;
            *y = dy + g_disc_center_y;
        } else {
            *x = dx + g_disc_center_x;
            *y = (int)((long)dy * g_aspect_scale_y >> 16) + g_disc_center_y;
        }
    } else {
        *x = (int)((long)dx * g_aspect_scale_x >> 16) + g_disc_center_x;
        *y = dy + g_disc_center_y;
    }
    return;
}
