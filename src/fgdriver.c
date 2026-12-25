/* fgdriver.c -- drawing functions that use the Fastgraph library, for the video
 * modes that the game does not draw itself (Ghidra segment 4e7e).
 *
 *     BCC -c -ml -v fgdriver.c        (without -N)
 */
struct gmode {                          /* 0x44 bytes */
    char *name;                         /* +0x00 */
    int  width;                         /* +0x04 */
    int  height;                        /* +0x06 */
    char _p08[0x3a];
    int  mode;                          /* +0x42: the number of the BIOS mode */
};

extern int  g_graphics_mode;            /* 0x6e26 */
extern struct gmode g_graphics_modes[]; /* 0x6b66 */

extern void gfx_set_position(int x, int y);                     /* 0x2667:07c1 */
extern int  printf(char *fmt, ...);
extern void exit(int code);
extern void fg_getimage(char *image, int width, int height);
extern int  fg_getmaxx(void);
extern int  fg_getmaxy(void);
extern int  fg_svgainit(int preference);
extern void fg_draw(int x, int y);
extern void fg_point(int x, int y);
extern void fg_putimage(char *image, int width, int height);
extern void fg_rect(int x1, int x2, int y1, int y2);
extern void fg_setcolor(int color);
extern void fg_setmode(int mode);
extern int  fg_testmode(int mode, int pages);

int  g_fg_pages;                        /* 0x6e7a: pages that fit in the memory */

/* fg_driver_init (4e7e:0001) */
void fg_driver_init(void)
{
    int mode, pages;

    mode = g_graphics_modes[g_graphics_mode].mode;
    if (mode >= 24 && fg_svgainit(0) == 0) {
        printf("\nUnable to initialize svga graphics mode: %s.\n",
               g_graphics_modes[g_graphics_mode].name);
        exit(1);
    }
    if (fg_testmode(mode, 0) == 0) {
        printf("\nUnable to initialize graphics mode: %s.\n",
               g_graphics_modes[g_graphics_mode].name);
        exit(1);
    }
    for (pages = 1; pages < 16; pages++)
        if (fg_testmode(mode, pages) == 0)
            break;
    g_fg_pages = pages - 1;
    fg_setmode(mode);
    g_graphics_modes[g_graphics_mode].width = fg_getmaxx() + 1;
    g_graphics_modes[g_graphics_mode].height = fg_getmaxy() + 1;
    return;
}

/* fg_driver_hline (4e7e:00c7) */
void fg_driver_hline(int x1, int x2, int y, int color)
{
    fg_setcolor(color);
    gfx_set_position(x1, y);
    fg_draw(x2, y);
}

/* fg_driver_vline (4e7e:00f2) */
void fg_driver_vline(int x, int y1, int y2, int color)
{
    fg_setcolor(color);
    gfx_set_position(x, y1);
    fg_draw(x, y2);
}

/* fg_driver_fill_box (4e7e:011d) */
void fg_driver_fill_box(int x1, int y1, int x2, int y2, int color)
{
    int t;

    fg_setcolor(color);
    if (x1 > x2) {
        t = x2;
        x2 = x1;
        x1 = t;
    }
    if (y1 > y2) {
        t = y2;
        y2 = y1;
        y1 = t;
    }
    fg_rect(x1, x2, y1, y2);
}

/* fg_driver_get_image (4e7e:0168) */
void fg_driver_get_image(int x1, int y1, int x2, int y2, int *image)
{
    int t;

    if (x1 > x2) {
        t = x2;
        x2 = x1;
        x1 = t;
    }
    if (y1 > y2) {
        t = y2;
        y2 = y1;
        y1 = t;
    }
    gfx_set_position(x1, y2);
    image[0] = x2 - x1 + 1;
    image[1] = y2 - y1 + 1;
    fg_getimage((char *)(image + 2), image[0], image[1]);
}

/* fg_driver_put_image (4e7e:01dc) */
void fg_driver_put_image(int x, int y, int *image)
{
    gfx_set_position(x, image[1] + y - 1);
    fg_putimage((char *)(image + 2), image[0], image[1]);
}

/* fg_driver_put_pixel (4e7e:0217) */
void fg_driver_put_pixel(int x, int y, int color)
{
    fg_setcolor(color);
    fg_point(x, y);
}
