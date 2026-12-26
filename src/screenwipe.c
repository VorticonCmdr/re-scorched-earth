/* screenwipe.c -- screen wipes (Ghidra segment 2917).
 *
 *     BCC -c -ml -N -v screenwipe.c    (-N ON: stack-check prologue present)
 *
 * screen_wipe (2917:000b, len 0xb7, myoff 0):
 *   Normalise the two corners so (x1,y1) is the top-left and (x2,y2) the
 *   bottom-right (xor-swap each axis when out of order), then clear the
 *   rectangle with one of seven wipe effects chosen by a dense switch.  The
 *   effect is the constant 1 (wipe_blocks_random); the other six cases are
 *   compiled in but never selected.  Each case calls its wipe routine with
 *   (x1, y1, x2, y2); all seven are forward intra-module calls -> one
 *   far-call-opt byte apiece (9a -> 90 0e e8) in the EXE.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SCREENWI.OBJ SCREENWI_TEXT 2917:000b 0xb7 0x0
 */

extern void wipe_blocks_ordered();      /* 2917:00ca (case 0) */
extern void wipe_blocks_random();       /* 2917:0201 (case 1, the one used) */
extern void wipe_radial();              /* 2917:026b (case 2) */
extern void wipe_from_centre();         /* 2917:0319 (case 3) */
extern void wipe_blinds();              /* 2917:041d (case 4) */
extern void wipe_columns();             /* 2917:046c (case 5) */
extern void wipe_shrinking_frames();    /* 2917:054a (case 6) */

screen_wipe(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    if (x1 > x2) {
        x1 ^= x2;
        x2 ^= x1;
        x1 ^= x2;
    }
    if (y1 > y2) {
        y1 ^= y2;
        y2 ^= y1;
        y1 ^= y2;
    }
    switch (1) {
    case 0:
        wipe_blocks_ordered(x1, y1, x2, y2);
        break;
    case 1:
        wipe_blocks_random(x1, y1, x2, y2);
        break;
    case 2:
        wipe_radial(x1, y1, x2, y2);
        break;
    case 3:
        wipe_from_centre(x1, y1, x2, y2);
        break;
    case 4:
        wipe_blinds(x1, y1, x2, y2);
        break;
    case 5:
        wipe_columns(x1, y1, x2, y2);
        break;
    case 6:
        wipe_shrinking_frames(x1, y1, x2, y2);
        break;
    }
}


int g_wipe_block_size = 5;              /* 0x1c66 */
int g_wipe_x1;                          /* 0xce50 */
int g_wipe_y1;                          /* 0xce52 */
int g_wipe_x2;                          /* 0xce54 */
int g_wipe_y2;                          /* 0xce56 */
extern int  g_color_panel;              /* 0xef28 */
extern void (*g_fill_rect)();           /* 0xef14 */
extern void (*g_hline)();               /* 0xef0c */
extern void (*g_vline)();               /* 0xef10 */
extern void scatter_begin();            /* 0x1676:0025 */
extern int  scatter_next();             /* 0x1676:015c */
extern void dissolve_all();             /* 0x165a:0027 */
extern void set_draw_color();           /* 0x3ea1:028f */
extern void draw_line();                /* 0x3ea1:01b3 */
extern void delay();                    /* 0:9af6 */

/* wipe_blocks_ordered (2917:00ca) */
void wipe_blocks_ordered(x1, y1, x2, y2)
register int x1, y1;
int x2, y2;
{
    int w, h, bx, by, ex, ey;

    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    w = (w + g_wipe_block_size - 1) / g_wipe_block_size;
    h = (h + g_wipe_block_size - 1) / g_wipe_block_size;
    scatter_begin(0, 0, w, h);
    while (scatter_next(&bx, &by) == 0) {
        ex = (bx + 1) * g_wipe_block_size + x1;
        if (ex > x2)
            ex = x2;
        ey = (by + 1) * g_wipe_block_size + y1;
        if (ey > y2)
            ey = y2;
        (*g_fill_rect)(g_wipe_block_size * bx + x1, g_wipe_block_size * by + y1,
                       ex, ey, g_color_panel);
    }
}

/* wipe_clear_block (2917:019a): dissolve callback */
void wipe_clear_block(bx, by)
int bx, by;
{
    register int ex, ey;

    ex = (bx + 1) * g_wipe_block_size + g_wipe_x1;
    if (ex > g_wipe_x2)
        ex = g_wipe_x2;
    ey = (by + 1) * g_wipe_block_size + g_wipe_y1;
    if (ey > g_wipe_y2)
        ey = g_wipe_y2;
    (*g_fill_rect)(g_wipe_block_size * bx + g_wipe_x1, g_wipe_block_size * by + g_wipe_y1,
                   ex, ey, g_color_panel);
}

/* wipe_blocks_random (2917:0201) */
void wipe_blocks_random(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    register int w, h;

    w = x2 - x1 + 1;
    h = y2 - y1 + 1;
    g_wipe_x1 = x1;
    g_wipe_y1 = y1;
    g_wipe_x2 = x2;
    g_wipe_y2 = y2;
    w = (w + g_wipe_block_size - 1) / g_wipe_block_size;
    h = (h + g_wipe_block_size - 1) / g_wipe_block_size;
    dissolve_all(w, h, wipe_clear_block);
}

/* wipe_radial (2917:026b): a line sweeping around the centre */
void wipe_radial(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int cx, cy;
    register int i;

    cx = ((x2 - x1 + 1) >> 1) + x1;
    cy = ((y2 - y1 + 1) >> 1) + y1;
    set_draw_color(g_color_panel);
    for (i = x1; i <= x2; i++)
        draw_line(cx, cy, i, y1);
    for (i = y1; i <= y2; i++)
        draw_line(cx, cy, x2, i);
    for (i = x2; i >= x1; i--)
        draw_line(cx, cy, i, y2);
    for (i = y2; i >= y1; i--)
        draw_line(cx, cy, x1, i);
}

/* wipe_from_centre (2917:0319): lines moving inwards, every third per pass */
void wipe_from_centre(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int pass, d, cx, cy, n;
    register int v;

    cx = ((x2 - x1 + 1) >> 1) + x1;
    cy = ((y2 - y1 + 1) >> 1) + y1;
    n = cx - x1 + 2;
    if (cy - y1 + 2 > n)
        n = cy - y1 + 2;
    for (pass = 0; pass < 3; pass++) {
        for (d = n + pass; d >= 0; d -= 3) {
            v = cx + d;
            if (v <= x2)
                (*g_vline)(v, y1, y2, g_color_panel);
            v = cx - d;
            if (v >= x1)
                (*g_vline)(v, y1, y2, g_color_panel);
            v = cy + d;
            if (v <= y2)
                (*g_hline)(x1, x2, v, g_color_panel);
            v = cy - d;
            if (v >= y1)
                (*g_hline)(x1, x2, v, g_color_panel);
            delay(1);
        }
    }
}

/* wipe_blinds (2917:041d) */
void wipe_blinds(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int step;
    register int i, y;

    step = 20;
    for (i = 0; i < step; i++) {
        delay(10);
        for (y = y1 + i; y <= y2; y += step)
            (*g_hline)(x1, x2, y, g_color_panel);
    }
}

/* wipe_columns (2917:046c): columns falling and rising in turn */
void wipe_columns(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int ex, h, step, n;
    register int x, i;

    h = y2 - y1;
    step = 20;
    for (i = 0; i <= h; i++) {
        n = 0;
        for (x = x1; x < x2; x += step) {
            ex = x + step;
            if (ex > x2)
                ex = x2;
            n++;
            if (n % 2 != 0)
                (*g_hline)(x, ex, y1 + i, g_color_panel);
            else
                (*g_hline)(x, ex, y2 - i, g_color_panel);
        }
    }
}

/* wipe_clear_frame (2917:04f1): clear the area between two rectangles */
void wipe_clear_frame(x1, y1, x2, y2, ix1, iy1, ix2, iy2)
int x1, y1, x2, y2, ix1, iy1, ix2, iy2;
{
    register int y;

    for (y = y1; y <= y2; y++) {
        if (iy1 <= y && y <= iy2) {
            (*g_hline)(x1, ix1, y, g_color_panel);
            (*g_hline)(ix2, x2, y, g_color_panel);
        } else
            (*g_hline)(x1, x2, y, g_color_panel);
    }
}

/* wipe_shrinking_frames (2917:054a) */
void wipe_shrinking_frames(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    int right, top, bottom, ix1, ix2, iy1, iy2, done;
    register int step, left;

    step = 5;
    done = 0;
    left = x1;
    right = x2;
    top = y1;
    bottom = y2;
    do {
        ix1 = left + step;
        ix2 = right - step;
        iy1 = top + step;
        iy2 = bottom - step;
        if (ix1 > ix2 || iy1 > iy2)
            done = 1;
        wipe_clear_frame(left, top, right, bottom, ix1, iy1, ix2, iy2);
        left = ix1;
        right = ix2;
        top = iy1;
        bottom = iy2;
    } while (done == 0);
}
