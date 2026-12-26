/* pixellist.cpp -- effects over a list of pixels (Ghidra segment 37d2).
 *
 *     BCC -c -ml -N -v -vi pixellist.cpp
 *
 * C++: it uses new and delete.  A list has three ints per pixel: x, y, colour.
 */
#include <new.h>

extern unsigned (*g_get_pixel)(int x, int y);           /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);    /* 0xeef4 */
extern int  g_field_left, g_field_right, g_field_top, g_field_bottom;
extern int  g_walls_wrap;                               /* 0x510e */
extern volatile int g_timer_ticks;                      /* 0xee78 */
extern void draw_sky_pixel(int x, int y);               /* 0x32c2:1519 */
extern void random_direction(double *dx, double *dy);   /* 0x2bf9:03f4 */
extern void beep(int freq, int ms);                     /* 0x4571:0007 */
extern "C" void delay(unsigned ms);                     /* 0:9af6 */
extern void out_of_memory();                            /* 0x3f15:0004 */

#define SIGN(a)  ((a) < 0.0 ? -1 : (a) > 0.0 ? 1 : 0)
#define DEAD     2000.0                 /* vx of a pixel that has landed */
#define OUTSIDE  -1000.0

/* clear_pixel_list (37d2:000b): restore the sky below the list */
void clear_pixel_list(int x0, int y0, int *list, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        draw_sky_pixel(list[0] + x0, list[1] + y0);
        list += 3;
    }
    return;
}

/* crumble_pixels (37d2:004a): the pixels slide down into a heap */
void crumble_pixels(int x0, int y0, int *list, int count)
{
    int *below;
    int done, step;
    int i;

    set_new_handler(0);
    below = new int[count];
    set_new_handler(out_of_memory);
    if (below == 0) {
        clear_pixel_list(x0, y0, list, count);
        return;
    }
    for (i = 0; i < count; i++) {
        draw_sky_pixel(list[i * 3] + x0, list[i * 3 + 1] + y0);
        below[i] = (*g_get_pixel)(list[i * 3] + x0, list[i * 3 + 1] + y0);
        (*g_put_pixel)(list[i * 3] + x0, list[i * 3 + 1] + y0, list[i * 3 + 2]);
    }
    done = 0;
    for (step = 0; step < 50 && done == 0; step++) {
        done = 1;
        for (i = 0; i < count; i++) {
            int dx, dy, c, moved;

            dx = list[i * 3];
            dy = list[i * 3 + 1];
            moved = 0;
            if (y0 + dy < g_field_bottom) {
                c = (*g_get_pixel)(x0 + dx, y0 + dy + 1);
                if (c > 0x69) {
                    dy++;
                    moved = 1;
                }
            }
            if (moved == 0) {
                c = (*g_get_pixel)(x0 + dx + SIGN(dx), y0 + dy);
                if (c > 0x69) {
                    dx += SIGN(dx);
                    moved = 1;
                }
            }
            if (moved != 0) {
                done = 0;
                (*g_put_pixel)(list[i * 3] + x0, list[i * 3 + 1] + y0, below[i]);
                list[i * 3] = dx;
                list[i * 3 + 1] = dy;
                below[i] = c;
                (*g_put_pixel)(x0 + dx, y0 + dy, list[i * 3 + 2]);
            }
        }
        delay(100);
    }
    for (i = 0; i < count; i++)
        (*g_put_pixel)(list[i * 3] + x0, list[i * 3 + 1] + y0, below[i]);
    delete[] below;
}

/* scatter_pixels (37d2:0392): the pixels fly apart; erase = only clear them */
void scatter_pixels(int x0, int y0, int *list, int count, int erase)
{
    double *vx, *vy, *px, *py;
    int active;
    int last;
    int i;

    if (erase != 0) {
        clear_pixel_list(x0, y0, list, count);
        return;
    }
    set_new_handler(0);
    vx = new double[count * 4];
    set_new_handler(out_of_memory);
    if (vx == 0) {
        clear_pixel_list(x0, y0, list, count);
        return;
    }
    vy = vx + count;
    px = vy + count;
    py = px + count;
    for (i = 0; i < count; i++) {
        random_direction(vx + i, vy + i);
        vx[i] = vx[i] * 400.0;
        vy[i] = vy[i] * 400.0;
        px[i] = list[i * 3] + x0;
        py[i] = list[i * 3 + 1] + y0;
        if (vy[i] < 0.0) {
            if (erase != 0) {
                vx[i] = DEAD;
                draw_sky_pixel((int)px[i], (int)py[i]);
            } else
                vy[i] = -vy[i];
        }
    }
    active = 1;
    last = g_timer_ticks;
    while (active != 0) {
        active = 0;
        if (g_timer_ticks - last < 30) {
            active = 1;
            continue;
        }
        last = g_timer_ticks;
        for (i = 0; i < count; i++) {
            double nx, ny;

            if (vx[i] == DEAD)
                continue;
            vy[i] = vy[i] - 40.0;
            nx = px[i] + vx[i] / 70.0;
            ny = py[i] - vy[i] / 70.0;
            active = 1;
            if ((int)nx == (int)px[i] && (int)ny == (int)py[i])
                continue;
            if (ny < g_field_top || ny > g_field_bottom)
                nx = OUTSIDE;
            else if (nx < g_field_left || nx > g_field_right) {
                if (g_walls_wrap == 0)
                    nx = OUTSIDE;
                else if (nx < g_field_left)
                    nx = g_field_right - (g_field_left - nx - 1.0);
                else
                    nx = g_field_left + (nx - g_field_right - 1.0);
            }
            if (nx == OUTSIDE || (*g_get_pixel)((int)nx, (int)ny) < 0x69) {
                if (px[i] >= g_field_left && px[i] <= g_field_right
                    && py[i] >= g_field_top && py[i] <= g_field_bottom)
                    draw_sky_pixel((int)px[i], (int)py[i]);
                vx[i] = DEAD;
                beep(50, 0);
            } else {
                draw_sky_pixel((int)px[i], (int)py[i]);
                (*g_put_pixel)((int)nx, (int)ny, list[i * 3 + 2]);
            }
            px[i] = nx;
            py[i] = ny;
        }
    }
    delete[] vx;
    return;
}
