/* videomodes.c -- the graphics modes and their drawing functions. No code: the data
 * lies between that of uidisc and digits.c (5f38:6b66).
 *
 *     BCC -c -ml -N -v videomodes.c
 */

struct gmode {                          /* 0x44 bytes */
    char *name;
    int  width, height;                 /* 0 = ask Fastgraph */
    int  colors;                        /* +0x08 */
    double aspect;                      /* +0x0a: height / width of a pixel */
    int  (*init)();                     /* +0x12 */
    int  (*fn[11])();                   /* +0x16: copied to g_put_pixel and the ones after it */
    int  mode;                          /* +0x42: number of the BIOS mode */
};

extern int fg_driver_init();
extern int fg_driver_put_pixel();
extern int fg_getpixel();
extern int palette_write();
extern int palette_read();
extern int palette_rotate();
extern int palette_buffer_set();
extern int fg_driver_hline();
extern int fg_driver_vline();
extern int fg_driver_fill_box();
extern int fg_driver_get_image();
extern int fg_driver_put_image();
extern int x360_set_mode();
extern int x360_put_pixel();
extern int x360_get_pixel();
extern int x360_hline();
extern int x360_vline();
extern int x360_fill_box();
extern int x360_get_image();
extern int x360_put_image();

struct gmode g_video_modes[9] = {       /* 0x6b66 */
    { "320x200", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x13 },
    { "320x240", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x16 },
    { "320x400", 0, 0, 256, 0.5,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x15 },
    { "320x480", 0, 0, 256, 0.5,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x17 },
    { "360x480", 360, 480, 256, 0.55,
      x360_set_mode,
      { x360_put_pixel, x360_get_pixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, x360_hline, x360_vline, x360_fill_box, x360_get_image, x360_put_image },
      0x00 },
    { "640x400", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x18 },
    { "640x480", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x19 },
    { "800x600", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x1a },
    { "1024x768", 0, 0, 256, 1.0,
      fg_driver_init,
      { fg_driver_put_pixel, fg_getpixel, palette_write, palette_read, palette_rotate,
        palette_buffer_set, fg_driver_hline, fg_driver_vline, fg_driver_fill_box, fg_driver_get_image, fg_driver_put_image },
      0x1b }
};
int g_graphics_mode_count = 9;          /* 0x6dca */
