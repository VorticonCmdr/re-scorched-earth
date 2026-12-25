/* updatewin.c -- the "update" info window body (Ghidra segment 4c2f).
 *
 *     BCC -c -ml -N -v updatewin.c     (-N ON: stack-check prologue present)
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/UPDATEWI.OBJ UPDATEWI_TEXT 4c2f:0025 0x20b 0x0
 *
 * update_window_draw (4c2f:0025, len 0x20b, myoff 0 -- the 0x25 bytes before it
 *   in segment 4c2f are the tail+data of the PREVIOUS module):
 *   Redraws the info window: a two-line sunken frame edge, "Round N of M", then
 *   either (during play) the wall type and the mountain name, or (in the shop)
 *   the round and the interest earned.
 *
 * *** PARTIAL / UNCERTAIN DRAFT -- expect many diffs; see the two flags below.
 */

/* ---- window descriptor -------------------------------------------------- */
struct uwindow {
    int x;                      /* +0x00 */
    int y;                      /* +0x02 */
    int w;                      /* +0x04 */
    char _pad6[0x20 - 6];       /* +0x06 .. +0x1f */
    char far *body;             /* +0x20 : far ptr; body[+0x4e] is a line step */
};

extern int  g_frame_light;      /* 0xef2e */
extern int  g_frame_dark;       /* 0xef30 */
extern int  g_text_color;       /* 0xef22 */
extern char g_text_buf[];       /* 0xe05e : sprintf scratch */
extern char far *g_fmt_round;   /* 0x23a8 */
extern int  g_round;            /* 0xe342 */
extern int  g_max_rounds;       /* 0x5160 */
extern int  g_shopping;         /* 0xee7a */
extern int  g_wall_type;        /* 0x5154 */
extern char far *g_wall_names[];/* 0x6294 : stride 4 (far ptr table) */
extern char far *g_fmt_walls;   /* 0x23a4 */
extern char g_str_681e[];       /* ds:0x681e literal */
extern char far *g_mountain;    /* 0xd4dc : object; vtable method +8 */
extern char g_str_6825[];       /* ds:0x6825 literal */

extern int (*g_hline)();        /* 0xef0c (x1,x2,y,color) */
extern void set_text_pen();     /* 3ea1:028f */
extern int  draw_string();      /* 4589:0684 (x,y,text) */

update_window_draw(win)
struct uwindow far *win;
{
    int y0;
    char far *mname;

    /* FLAG 1 (top call 4c2f:0035): the binary does
     *     mov ax,0x3c2f ; mov bx,0x17 ; lcall 0,0x2d25
     * i.e. a helper CALLED WITH ARGS IN REGISTERS (ax = a segment fixup
     * 0x3c2f, bx = 0x17), NO stack push.  That is not expressible in portable
     * C and will not reproduce from a normal call.  Likely original inline asm
     * or a __fastcall/register-arg windowing helper -- needs the live debugger
     * to resolve.  Left as this call so the rest lines up for inspection. */
    open_update_window();   /* <-- placeholder for the register-arg helper */

    y0 = win->y + *(int far *)(win->body + 0x4e) + 3;

    /* sunken frame: light line at y0-1, dark line at y0 (itemdesc-style) */
    (*g_hline)(win->x + 5, win->w - 5, win->y + *(int far *)(win->body + 0x4e) + 2,
               g_frame_light);
    (*g_hline)(win->x + 5, win->w - 5, win->y + *(int far *)(win->body + 0x4e) + 3,
               g_frame_dark);

    set_text_pen(g_text_color);

    sprintf(g_text_buf, g_fmt_round, g_round, g_max_rounds);
    draw_string(win->x + 5, y0 + 5, g_text_buf);

    if (g_shopping == 0) {
        sprintf(g_text_buf, g_str_681e, g_fmt_walls, g_wall_names[g_wall_type]);
        draw_string(win->x + 5, y0 + 0x11, g_text_buf);
        mname = mountain_name(g_mountain);   /* (*g_mountain->vtable[8])() */
        if (mname != 0) {
            sprintf(g_text_buf, g_str_6825, mname);
            draw_string(win->x + 5, y0 + 0x1d, g_text_buf);
        }
    } else {
        /* FLAG 2 (shop branch 4c2f:01a4..0223): BigInt interest math via the
         * far-pointer helpers 1089:00de, 0aa8:003b, 0af7:00e3 over a local
         * BigInt at [bp-4] (size 6, [bp-0x16]=6) and globals 0x5182/0x20bc/
         * 0x235c, formatted with ds:0x6833 into buffer 0xe15e.  The BigInt ABI
         * is not yet reconstructed; this branch is a best-effort stub and will
         * diff heavily.  Deferred pending the BigInt helper signatures. */
        shop_interest_line(win);
    }
}
