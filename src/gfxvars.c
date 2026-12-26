/* gfxvars.c -- variables of the graphics and pointer code. No code: the data lies
 * between that of digits.c and dbgprintf.c (5f38:6e26 and eef4).
 *
 *     BCC -c -ml -N -v gfxvars.c
 */


int g_graphics_mode = 4;                /* 0x6e26 */
int g_box_edge_rows = 3;                /* 0x6e28 */
int g_draw_color = 1;                   /* 0x6e2a */
int g_color_count = 256;                /* 0x6e2c */
double cfg_mouse_rate = 1.0;            /* 0x6e2e */
double g_mouse_scale_x = 1.0;           /* 0x6e36 */
int g_mouse_present = 0;                /* 0x6e3e */
int g_joystick_present = 0;             /* 0x6e40 */
int g_use_joystick = 0;                 /* 0x6e42 */
int g_joy_dead_zone = 8;                /* 0x6e44 */
double g_joystick_scale_y = 1.0;        /* 0x6e46 */
double g_joystick_scale_x = 1.0;        /* 0x6e4e */
int g_joystick_rest_x = 0;              /* 0x6e56 */
int g_joystick_rest_y = 0;              /* 0x6e58 */
double g_pixel_aspect = 1.0;            /* 0x6e5a */
void (*g_put_pixel)();                  /* 0xeef4 */
int (*g_get_pixel)();                   /* 0xeef8 */
void (*g_palette_upload)();             /* 0xeefc */
int (*g_palette_read)();             /* 0xef00 */
void (*g_palette_rotate)();             /* 0xef04 */
void (*g_palette_set_entry)();          /* 0xef08 */
void (*g_hline)(int x1, int x2, int y, int color); /* 0xef0c */
void (*g_vline)(int x, int y1, int y2, int color); /* 0xef10 */
void (*g_fill_rect)();                  /* 0xef14 */
int (*g_save_rect)();                /* 0xef18 */
int (*g_restore_rect)();             /* 0xef1c */
int g_color_cursor;                     /* 0xef20 */
int g_color_text;                       /* 0xef22 */
int g_color_disabled;                   /* 0xef24 */
int g_color_white;                      /* 0xef26 */
int g_color_panel;                      /* 0xef28 */
int g_color_grey45;                     /* 0xef2a */
int g_color_black;                      /* 0xef2c */
int g_color_light_edge;                 /* 0xef2e */
int g_color_dark_edge;                  /* 0xef30 */
int g_color_shadow_edge;                /* 0xef32 */
unsigned g_aspect_scale_x;              /* 0xef34 */
unsigned g_aspect_scale_y;              /* 0xef36 */
int g_field_bottom;                     /* 0xef38 */
int g_screen_bottom;                    /* 0xef3a */
int g_field_right;                      /* 0xef3c */
int g_screen_right;                     /* 0xef3e */
int g_field_top;                        /* 0xef40 */
int g_field_left;                       /* 0xef42 */
int g_use_mouse;                        /* 0xef44 */
int cfg_sound;                          /* 0xef46 */
