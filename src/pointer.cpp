/* pointer.cpp -- mouse and joystick pointer (Ghidra segment 54e7).
 *
 *     BCC -c -ml -v pointer.cpp        (-N OFF)
 *
 * C++: the colours in the arrow table are variables, so the compiler makes a
 * static constructor (init_pointer_colors, 0798).  They are still 0 when it
 * runs; main sets the real ones with pointer_set_colors.
 */
#include <dos.h>

struct shape_pixel { int x, y, color; };

extern int  g_color_white;              /* 0xef26 */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_light_edge;         /* 0xef2e */
extern int  g_color_dark_edge;          /* 0xef30 */
extern int  g_color_shadow_edge;        /* 0xef32 */
extern int  g_color_panel;              /* 0xef28 */

int  g_pointer_on = 0;                  /* 0x7030 */
int  g_pointer_show_count = 0;          /* 0x7032: drawn while > 0 */
int  g_pointer_shape_id = -1;           /* 0x7034 */
int  g_pointer_x = 180;                   /* 0x7036 */
int  g_pointer_y = 240;                   /* 0x7038 */
struct shape_pixel g_pointer_arrow[28] = {      /* 0x703a */
    { 0, 0, g_color_white },
    { 0, 1, g_color_white },
    { 0, 2, g_color_white },
    { 0, 3, g_color_white },
    { 0, 4, g_color_white },
    { 3, 4, g_color_disabled },
    { 4, 5, g_color_disabled },
    { 5, 6, g_color_disabled },
    { 1, 0, g_color_light_edge },
    { 2, 0, g_color_light_edge },
    { 3, 0, g_color_light_edge },
    { 4, 0, g_color_light_edge },
    { 1, 4, g_color_dark_edge },
    { 2, 3, g_color_dark_edge },
    { 3, 2, g_color_dark_edge },
    { 4, 1, g_color_dark_edge },
    { 4, 3, g_color_shadow_edge },
    { 5, 4, g_color_shadow_edge },
    { 6, 5, g_color_shadow_edge },
    { 1, 1, g_color_panel },
    { 1, 2, g_color_panel },
    { 1, 3, g_color_panel },
    { 2, 1, g_color_panel },
    { 2, 2, g_color_panel },
    { 3, 1, g_color_panel },
    { 3, 3, g_color_panel },
    { 4, 4, g_color_panel },
    { 5, 5, g_color_panel }
};

union REGS g_mouse_in;                  /* 0xf1ce */
union REGS g_mouse_out;                 /* 0xf1de */
int  g_pointer_min_x;                   /* 0xf1ee */
int  g_pointer_min_y;                   /* 0xf1f0 */
int  g_pointer_width;                   /* 0xf1f2 */
int  g_pointer_height;                  /* 0xf1f4 */
int  g_pointer_pixels;                  /* 0xf1f6 */
int  g_pointer_saved[28];               /* 0xf1f8: the screen below */
struct shape_pixel g_pointer_shape[28]; /* 0xf230 */

extern int  g_screen_right;             /* 0xef3e */
extern int  g_screen_bottom;            /* 0xef3a */
extern int  g_use_mouse;                /* 0xef44 */
extern int  g_mouse_present;            /* 0x6e3e */
extern int  g_joystick_present;         /* 0x6e40 */
extern int  g_use_joystick;             /* 0x6e42 */
extern double cfg_mouse_rate;           /* 0x6e2e */
extern double g_mouse_scale_x;          /* 0x6e36 */
extern double g_joystick_scale_y;       /* 0x6e46 */
extern double g_joystick_scale_x;       /* 0x6e4e */
extern int  g_joystick_rest_x;          /* 0x6e56 */
extern int  g_joystick_rest_y;          /* 0x6e58 */
extern int  (*g_get_pixel)(int x, int y);               /* 0xeef8 */
extern void (*g_put_pixel)(int x, int y, int color);    /* 0xeef4 */

extern void beep(int freq, int ms);                     /* 0x4571:0007 */
extern void joystick_to_step(int *dx, int *dy);         /* 0x21dd:0005 */
extern int  fg_initjoy(int n);                          /* 0x483d:0005 */
extern int  fg_getxjoy(int n);                          /* 0x4834:0007 */
extern int  fg_getyjoy(int n);                          /* 0x4838:000e */
extern int  fg_button(int n);                           /* 0x465f:0001 */
int  mouse_get_buttons();
void mouse_get_motion(int *dx, int *dy);
void pointer_set_shape(int shape);

/* pointer_set_colors (54e7:0009) */
void pointer_set_colors(int c0, int c1, int c2, int c3, int c4, int c5)
{
    g_pointer_arrow[0].color = c0;
    g_pointer_arrow[1].color = c0;
    g_pointer_arrow[2].color = c0;
    g_pointer_arrow[3].color = c0;
    g_pointer_arrow[4].color = c0;
    g_pointer_arrow[5].color = c1;
    g_pointer_arrow[6].color = c1;
    g_pointer_arrow[7].color = c1;
    g_pointer_arrow[8].color = c2;
    g_pointer_arrow[9].color = c2;
    g_pointer_arrow[10].color = c2;
    g_pointer_arrow[11].color = c2;
    g_pointer_arrow[12].color = c3;
    g_pointer_arrow[13].color = c3;
    g_pointer_arrow[14].color = c3;
    g_pointer_arrow[15].color = c3;
    g_pointer_arrow[16].color = c4;
    g_pointer_arrow[17].color = c4;
    g_pointer_arrow[18].color = c4;
    g_pointer_arrow[19].color = c5;
    g_pointer_arrow[20].color = c5;
    g_pointer_arrow[21].color = c5;
    g_pointer_arrow[22].color = c5;
    g_pointer_arrow[23].color = c5;
    g_pointer_arrow[24].color = c5;
    g_pointer_arrow[25].color = c5;
    g_pointer_arrow[26].color = c5;
    g_pointer_arrow[27].color = c5;
}

/* pointer_enable (54e7:0097): hide it before switching off (beeps if not) */
void pointer_enable(int on)
{
    if (g_pointer_show_count != 0)
        beep(200, 40);
    if (on != g_pointer_on)
        g_pointer_on = on;
}

/* pointer_init (54e7:00bf): 0 if the chosen device is missing */
int pointer_init()
{
    g_pointer_x = g_screen_right >> 1;
    g_pointer_y = g_screen_bottom >> 1;
    pointer_set_shape(0);
    if (g_use_joystick != 0 && g_joystick_present == 0)
        return 0;
    if (g_use_mouse != 0 && g_mouse_present == 0)
        return 0;
    if (g_use_joystick != 0 || g_use_mouse != 0)
        g_pointer_on = 1;
    return 1;
}

/* pointer_is_visible (54e7:0117) */
int pointer_is_visible()
{
    if (g_pointer_on == 0 || g_pointer_show_count < 1)
        return 0;
    return 1;
}

/* pointer_reset_show (54e7:0133) */
void pointer_reset_show()
{
    if (g_pointer_on == 0)
        return;
    g_pointer_show_count = 0;
}

/* pointer_show (54e7:0147): calls nest with pointer_hide */
void pointer_show()
{
    int i;

    if (g_pointer_on == 0)
        return;
    if (++g_pointer_show_count == 1) {
        for (i = 0; i < g_pointer_pixels; i++) {
            g_pointer_saved[i] = (*g_get_pixel)(g_pointer_shape[i].x + g_pointer_x,
                                                g_pointer_shape[i].y + g_pointer_y);
            (*g_put_pixel)(g_pointer_shape[i].x + g_pointer_x,
                           g_pointer_shape[i].y + g_pointer_y, g_pointer_shape[i].color);
        }
    }
}

/* pointer_hide (54e7:01c5) */
void pointer_hide()
{
    int i;

    if (g_pointer_on == 0)
        return;
    if (--g_pointer_show_count == 0) {
        for (i = 0; i < g_pointer_pixels; i++)
            (*g_put_pixel)(g_pointer_shape[i].x + g_pointer_x,
                           g_pointer_shape[i].y + g_pointer_y, g_pointer_saved[i]);
    }
    return;
}

/* pointer_update (54e7:0213): move it with the device and redraw */
void pointer_update()
{
    int x, y;
    int i;

    if (g_pointer_on == 0 || g_pointer_show_count <= 0)
        return;
    if (g_use_joystick != 0) {
        x = fg_getxjoy(1);
        y = fg_getyjoy(1);
        joystick_to_step(&x, &y);
        x = g_pointer_x + x * g_joystick_scale_x;
        y = g_pointer_y + y * g_joystick_scale_y;
    } else {
        mouse_get_motion(&x, &y);
        x = g_pointer_x + x * g_mouse_scale_x;
        y = g_pointer_y + y * cfg_mouse_rate;
    }
    if (x < g_pointer_min_x)
        x = g_pointer_min_x;
    if (y < g_pointer_min_y)
        y = g_pointer_min_y;
    if (g_screen_right - g_pointer_width < x)
        x = g_screen_right - g_pointer_width;
    if (g_screen_bottom - g_pointer_height < y)
        y = g_screen_bottom - g_pointer_height;
    if (x != g_pointer_x || y != g_pointer_y) {
        for (i = 0; i < g_pointer_pixels; i++)
            (*g_put_pixel)(g_pointer_shape[i].x + g_pointer_x,
                           g_pointer_shape[i].y + g_pointer_y, g_pointer_saved[i]);
        g_pointer_x = x;
        g_pointer_y = y;
        for (i = 0; i < g_pointer_pixels; i++) {
            g_pointer_saved[i] = (*g_get_pixel)(g_pointer_shape[i].x + g_pointer_x,
                                                g_pointer_shape[i].y + g_pointer_y);
            (*g_put_pixel)(g_pointer_shape[i].x + g_pointer_x,
                           g_pointer_shape[i].y + g_pointer_y, g_pointer_shape[i].color);
        }
    }
    return;
}

/* pointer_track (54e7:03f9): the same without drawing.  The goto is a guess:
 * the end of the two branches is not shared here, as it is in pointer_update. */
void pointer_track()
{
    int x, y;

    if (g_pointer_on == 0)
        return;
    if (g_use_joystick != 0) {
        x = fg_getxjoy(1);
        y = fg_getyjoy(1);
        joystick_to_step(&x, &y);
        x = g_pointer_x + x * g_joystick_scale_x;
        y = g_pointer_y + y * g_joystick_scale_y;
        goto clamp;
    } else {
        mouse_get_motion(&x, &y);
        x = g_pointer_x + x * g_mouse_scale_x;
        y = g_pointer_y + y * cfg_mouse_rate;
    }
clamp:
    if (x < g_pointer_min_x)
        x = g_pointer_min_x;
    if (y < g_pointer_min_y)
        y = g_pointer_min_y;
    if (g_screen_right - g_pointer_width < x)
        x = g_screen_right - g_pointer_width;
    if (g_screen_bottom - g_pointer_height < y)
        y = g_screen_bottom - g_pointer_height;
    g_pointer_x = x;
    g_pointer_y = y;
    return;
}

/* pointer_get (54e7:0533): buttons and, unless x is 0, the position */
int pointer_get(int *x, int *y)
{
    if (g_pointer_on == 0)
        return 0;
    if (x != 0) {
        *x = g_pointer_x;
        *y = g_pointer_y;
    }
    if (g_use_joystick != 0)
        return fg_button(1);
    return mouse_get_buttons();
}

/* pointer_set_pos (54e7:0575) */
void pointer_set_pos(int x, int y)
{
    if (g_pointer_on == 0)
        return;
    pointer_hide();
    g_pointer_x = x;
    g_pointer_y = y;
    if (g_pointer_x < g_pointer_min_x)
        g_pointer_x = g_pointer_min_x;
    if (g_pointer_y < g_pointer_min_y)
        g_pointer_y = g_pointer_min_y;
    if (g_screen_right - g_pointer_width < g_pointer_x)
        g_pointer_x = g_screen_right - g_pointer_width;
    if (g_screen_bottom - g_pointer_height < g_pointer_y)
        g_pointer_y = g_screen_bottom - g_pointer_height;
    pointer_show();
    return;
}

/* pointer_exit (54e7:05e5) */
void pointer_exit()
{
    if (g_pointer_on == 0)
        return;
    g_pointer_on = 0;
    if (g_use_joystick != 0)
        ;
    else {
        g_mouse_in.x.ax = 0x21;
        int86(0x33, &g_mouse_in, &g_mouse_out);
    }
    return;
}

/* mouse_get_buttons (54e7:061c) */
int mouse_get_buttons()
{
    g_mouse_in.x.ax = 3;
    int86(0x33, &g_mouse_in, &g_mouse_out);
    return g_mouse_out.x.bx;
}

/* mouse_detect (54e7:063e): -1 if there is a mouse driver */
int mouse_detect()
{
    g_mouse_in.x.ax = 0;
    int86(0x33, &g_mouse_in, &g_mouse_out);
    return g_mouse_out.x.ax == 0 ? 0 : -1;
}

/* mouse_get_motion (54e7:066b): movement since the last call */
void mouse_get_motion(int *dx, int *dy)
{
    g_mouse_in.x.ax = 0x0b;
    int86(0x33, &g_mouse_in, &g_mouse_out);
    *dx = g_mouse_out.x.cx;
    *dy = g_mouse_out.x.dx;
    return;
}

/* mouse_get_type (54e7:069c): 4 = PS/2 */
int mouse_get_type()
{
    g_mouse_in.x.ax = 0x24;
    int86(0x33, &g_mouse_in, &g_mouse_out);
    return g_mouse_out.h.ch;
}

/* pointer_set_shape (54e7:06c0): 0, the arrow, is the only shape */
void pointer_set_shape(int shape)
{
    int i;

    if (shape == g_pointer_shape_id)
        return;
    pointer_hide();
    g_pointer_shape_id = shape;
    switch (shape) {
    case 0:
        g_pointer_min_x = 0;
        g_pointer_min_y = 0;
        g_pointer_width = 5;
        g_pointer_height = 5;
        g_pointer_pixels = 28;
        for (i = 0; i < g_pointer_pixels; i++) {
            g_pointer_shape[i].x = g_pointer_arrow[i].x;
            g_pointer_shape[i].y = g_pointer_arrow[i].y;
            g_pointer_shape[i].color = g_pointer_arrow[i].color;
        }
        break;
    default:
        break;
    }
    pointer_show();
    return;
}

/* detect_pointers (54e7:074d) */
void detect_pointers()
{
    if (fg_initjoy(1) == 0) {
        g_joystick_present = 1;
        g_joystick_rest_x = fg_getxjoy(1);
        g_joystick_rest_y = fg_getyjoy(1);
    } else
        g_joystick_present = 0;
    if (mouse_detect())
        g_mouse_present = 1;
    else
        g_mouse_present = 0;
}
