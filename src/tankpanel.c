/* tankpanel.c -- the Fuel / Move panel and its input loop (Ghidra segment 3667).
 *
 *     BCC -c -ml -N -v tankpanel.c      (-N on; DOS name TANKPANL.C)
 *
 * tank_move_panel (3667:0004, len 0x2d8, myoff 0):   SOURCE-EXACT (-N -v);
 *   14 link-layout bytes only: 5 forward far-call-opt (9a->90) + a 1-byte
 *   TLINK word-align pad before the tail key-scancode array {1,0x20,0x4b,
 *   0x4d,0x216,0x216} (shifts the 8 table bytes). 0 genuine diffs.
 *   STATUS: fork-drafted, structurally plausible but needs an interactive
 *   section-by-section pass.  Known divergences: (1) the `||` guard passes
 *   both Player far-pointers uniformly, but the build caches g_current_player's
 *   segment in cx for the tank_can_move call and re-reads it for player_fuel
 *   (asymmetric, 4 bytes shorter here); (2) the 4-case switch (1/0x20/0x4b/0x4d)
 *   must reproduce BC4's value-scan jump-table + the 16-byte table after the
 *   retf; (3) the save/restore handle width.  Several forward intra-module
 *   calls (draw_move_arrow/tank_move_step/settle) are expected far-call-opt
 *   bytes.  DEFERRED for a focused pass.
 *   void tank_move_panel(void)
 *   Shown when the current tank may drive.  Bails out at once if the tank
 *   cannot move or has no fuel.  Otherwise it saves the screen under a small
 *   panel, paints three boxes (left arrow / fuel readout / right arrow), draws
 *   the two move arrows and the fuel number, then runs an input loop: it waits
 *   for the previous key and mouse button to be released, then polls the
 *   keyboard and (if no key) the mouse.  A mouse click inside the panel maps to
 *   a virtual key by hot-spot (whole strip = Esc=1, left box = Left=0x4b, right
 *   box = Right=0x4d).  A switch on the key: Esc or 'D' (0x20) tears the panel
 *   down (restore screen, settle the tank if it moved, recolour) and returns;
 *   Left/Right beep if out of fuel or against the wall, else step the tank one
 *   pixel (and return if the tank fell off a ledge); anything else re-loops.
 *
 * Segment 3667 has 5 functions (tank_move_panel 0004, draw_move_arrow 02dc,
 * tank_move_step 0443, tank_settle_after_move 06d1, gfx_set_position 07c1);
 * reconstruct ONLY the leading one here.  draw_move_arrow (0x2dc),
 * tank_move_step (0x443) and tank_settle_after_move (0x6d1) are FORWARD
 * intra-module calls -> each call site is a far call in the OBJ that TLINK
 * rewrites to nop;push cs;call near, i.e. 1 expected unmasked diff byte per
 * call site (5 sites: arrow x2, move_step x2, settle x1).
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/TANKPANL.OBJ TANKPANL_TEXT 3667:0004 0x2d8 0x0
 *
 * UNCERTAINTIES (fork draft, NOT compiled):
 *  - register alloc: only si is saved (enter 6, push si) -> ONE register var,
 *    `key` -> si; mx[bp-2], my[bp-4] on the stack (address-taken by the mouse
 *    call); the switch scrutinee copy is the compiler temp [bp-6].  If BC4 does
 *    not put `key` in si, mark it `register`.
 *  - the SWITCH (cases 1, 0x20, 0x4b, 0x4d) must make BC4 emit its value-table
 *    scan: `cx=4; bx=table; cmp cs:[bx],key; je; bx+=2; loop; jmp default;
 *    jmp cs:[bx+8]` with the 16-byte table (4 keys + 4 targets) after the retf.
 *    1 and 0x20 share a target (fall-through cases).  If BC4 picks an if/else
 *    chain instead, the case VALUE ORDER (1,0x20,0x4b,0x4d) and fall-through
 *    pairing are what drive the table.
 *  - the two range tests in the hot-spot use the panel-x expression on the LEFT
 *    (`g_panel_x+K <= mx && g_panel_x+K2 >= mx`) to match `cmp ax,[bp-2]`.
 *  - mouse helpers named by address (44e7:0147 begin, 0213 refresh, 01c5 end,
 *    0533 button+pos); 0533 takes two `int far *` (the release-poll call passes
 *    two null far pointers).  poll_input (21e6:0220) returns a scancode, 0x80 =
 *    none; NOTE other src/*.c name 21e6:0220 differently (present_frame etc.) --
 *    address is masked so the name does not affect bytes.
 *  - sprintf arg1 (g_move_label @0x2328, a far char*) and the format string
 *    (@0x53a0) are masked data; only the push shape matters.
 *  - save/restore screen handle is a long in g_saved_area (0xe6fe low / 0xe700
 *    high); save returns it in dx:ax.
 *  - play_tone(0xc8,0x28) arg order guessed (first arg = last push = 0xc8).
 *  - g_move_dirty (0x539e) is the "tank actually moved" flag checked before
 *    tank_settle_after_move; it is cleared to 0 at panel open but SET elsewhere
 *    (probably by tank_move_step); here we only read/clear it.
 */

struct player {
    char _pad00[8];
    int  half_width;                /* +0x08 */
    char _pad0a[4];
    int  x;                         /* +0x0e */
    int  y;                         /* +0x10 */
    int  f12, f14;                  /* +0x12 */
    char _pad16[0x7c];
    int  power;                     /* +0x92 */
    char _pad94[0xca - 0x94];
};

extern struct player far *g_current_player; /* 0x5182 (off) / 0x5184 (seg)    */

extern int  g_screen_right;         /* 0xef3e : width - 1                     */
extern int  g_field_top;            /* 0xef40                                 */
extern int  g_field_left;           /* 0xef42                                 */
extern int  g_field_right;          /* 0xef3c                                 */
extern int  g_color_panel;          /* 0xef28                                 */
extern int  g_color_text;           /* 0xef22                                 */
extern int  g_panel_x;              /* 0xe6fc : left column of the panel      */
extern long g_saved_area;           /* 0xe6fe/0xe700 : save/restore handle    */
extern int  g_move_dirty;           /* 0x539e : set if the tank actually moved*/
extern char g_text_buffer[];        /* 0xe05e                                 */
extern char g_fmt_fuel[];           /* 0x53a0 : sprintf format                */
extern char far *g_move_label;      /* 0x2328/0x232a                          */

/* same-module (seg 3667) forward calls -> far-call-opt */
extern void draw_move_arrow();      /* 3667:02dc : (x, y, dir)                */
extern int  tank_move_step();       /* 3667:0443 : (dir) -> nonzero if fell   */
extern void tank_settle_after_move();/* 3667:06d1                             */

/* other segments (masked far calls) */
extern int  tank_can_move();        /* 2a16:06be : (Player far*)              */
extern int  player_fuel();          /* 2a16:06e9 : (Player far*)              */
extern long save_screen_area();     /* 3ed0:000d : (x1,y1,x2,y2) -> handle    */
extern void restore_screen_area();  /* 3ed0:01f4 : (handle)                   */
extern void fill_rect();            /* 3dab:000b : (x,y,w,h,colour)           */
extern void set_draw_color();       /* 3ea1:028f : (colour)                   */
extern int  sprintf();              /* 0:5754                                 */
extern int  draw_text();            /* 4589:0684 : (x,y,text)                 */
extern void mouse_begin();          /* 44e7:0147                              */
extern void mouse_refresh();        /* 44e7:0213                              */
extern void mouse_end();            /* 44e7:01c5                              */
extern int  mouse_button();         /* 44e7:0533 : (int far*x, int far*y)     */
extern int  poll_input();           /* 21e6:0220 : -> scancode, 0x80 = none   */
extern void recolor_landscape();    /* 3912:0465                              */
extern void play_tone();            /* 4571:0007 : (freq, dur)                */

void tank_move_panel()
{
    int mx;                         /* [bp-2] */
    int my;                         /* [bp-4] */
    int key;                        /* si     */

    if (tank_can_move(g_current_player) == 0 || player_fuel(g_current_player) == 0)
        return;

    g_panel_x = (g_screen_right - 100) >> 1;
    g_move_dirty = 0;
    g_saved_area = save_screen_area(g_panel_x, g_field_top,
                                    g_panel_x + 0x70, g_field_top + 0x14);
    fill_rect(g_panel_x,        g_field_top, 0x12, 0x14, g_color_panel);
    fill_rect(g_panel_x + 0x5c, g_field_top, 0x12, 0x14, g_color_panel);
    fill_rect(g_panel_x + 0x13, g_field_top, 0x48, 0x14, g_color_panel);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, g_fmt_fuel, g_move_label, player_fuel(g_current_player));
    draw_text(g_panel_x + 0x18, g_field_top + 5, g_text_buffer);
    draw_move_arrow(g_panel_x + 5,    g_field_top + 0xa, -1);
    draw_move_arrow(g_panel_x + 0x69, g_field_top + 0xa, 1);
    mouse_begin();

    for (;;) {
        while (poll_input() != 0x80)
            ;
        while (mouse_button((int far *)0, (int far *)0) != 0)
            ;
        key = 0;
        do {
            mouse_refresh();
            key = poll_input();
            if (key == 0x80)
                key = 0;
            if (key == 0) {
                if (mouse_button(&mx, &my) != 0) {
                    if (g_field_top <= my && g_field_top + 0x14 >= my) {
                        if (g_panel_x + 0x14 <= mx && g_panel_x + 0x50 >= mx)
                            key = 1;
                        if (g_panel_x <= mx && g_panel_x + 0x14 >= mx)
                            key = 0x4b;
                        if (g_panel_x + 0x50 <= mx && g_panel_x + 0x64 >= mx)
                            key = 0x4d;
                    }
                }
            }
        } while (key == 0);

        switch (key) {
        case 1:
        case 0x20:
            mouse_end();
            restore_screen_area(g_saved_area);
            if (g_move_dirty != 0)
                tank_settle_after_move();
            recolor_landscape();
            return;
        case 0x4b:
            if (player_fuel(g_current_player) == 0
                    || g_current_player->x < g_field_left + 9)
                play_tone(0xc8, 0x28);
            else if (tank_move_step(-1))
                return;
            break;
        case 0x4d:
            if (player_fuel(g_current_player) == 0
                    || g_current_player->x > g_field_right - 9)
                play_tone(0xc8, 0x28);
            else if (tank_move_step(1))
                return;
            break;
        }
    }
}

extern int  cfg_sound;              /* 0xef46 */
extern int  cfg_status_bar;         /* 0x5142 */
extern int  g_field_bottom;         /* 0xef38 */
extern unsigned (*g_get_pixel)();   /* 0xeef8 */
extern void (*g_put_pixel)();       /* 0xeef4 */
extern void (*g_fill_rect)();       /* 0xef14 */
extern void player_use_fuel();      /* 2a16:0718 */
extern void player_set_angle();     /* 2a16:135d */
extern void erase_tank();           /* 3912:015d */
extern void update_barrel();        /* 3912:021f */
extern void draw_tank();            /* 3912:0007 */
extern void sound();                /* 0:a281 */
extern void speaker_off();          /* 4571:0168 */
extern void status_draw_fuel();     /* 3713:0265 */
extern void drop_tanks();           /* 1975:0008 */
extern void settle_after_shot();    /* 1a4a:23f8 */

/* draw_move_arrow (3667:02dc): from the tip (x,y) backwards; dir 1 = right */
void draw_move_arrow(x, y, dir)
register int x, y;
int dir;
{
    (*g_put_pixel)(x, y, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 2, g_color_text);
    (*g_put_pixel)(x, y + 2, g_color_text);
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
    x -= dir;
    (*g_put_pixel)(x, y - 1, g_color_text);
    (*g_put_pixel)(x, y, g_color_text);
    (*g_put_pixel)(x, y + 1, g_color_text);
}

/* tank_move_step (3667:0443): one pixel left or right, up to 3 up or down;
 * returns 1 if the tank fell off a ledge. */
int tank_move_step(dir)
int dir;
{
    int edge, nx, n, fell;
    struct player far *p;
    int c, done, tries;
    register int ny, i;

    fell = 0;
    nx = g_current_player->x + dir;
    ny = g_current_player->y;
    edge = g_current_player->x + g_current_player->half_width * dir;
    if ((i = (*g_get_pixel)(edge, ny)) < 0x69) {
        n = 1;
        ny--;
        while ((*g_get_pixel)(edge, ny) < 0x69) {
            n++;
            ny--;
            if (n == 4)
                return 0;
        }
        player_use_fuel(g_current_player, n);
    } else {
        done = 0;
        tries = 0;
        do {
            for (i = -g_current_player->half_width; g_current_player->half_width >= i; i++) {
                if ((c = (*g_get_pixel)(nx + i, ny + 1)) < 0x69)
                    done = 1;
                if (c >= 0x96 && c <= 0xa9)
                    done = 1;
            }
            if (done == 0) {
                tries++;
                if (tries == 4) {
                    done = 1;
                    fell = 1;
                    ny = g_current_player->y;
                } else
                    ny++;
            }
        } while (done == 0);
    }
    player_use_fuel(g_current_player, 1);
    g_move_dirty = 1;
    erase_tank(g_current_player);
    g_current_player->f12 = 0;
    g_current_player->f14 = 0;
    g_current_player->x = nx;
    g_current_player->y = ny;
    player_set_angle(g_current_player, dir, g_current_player->power);
    update_barrel(g_current_player);
    p = g_current_player;
    draw_tank(p, 1, 0);
    if (cfg_sound != 0)
        sound(20);
    set_draw_color(g_color_panel);
    (*g_fill_rect)(g_panel_x + 0x18, g_field_top + 5, g_panel_x + 0x59, g_field_top + 0x10,
                   g_color_panel);
    set_draw_color(g_color_text);
    sprintf(g_text_buffer, "%s: %d", g_move_label, player_fuel(g_current_player));
    draw_text(g_panel_x + 0x18, g_field_top + 5, g_text_buffer);
    if (cfg_status_bar != 0)
        status_draw_fuel(g_current_player, 1);
    if (cfg_sound != 0)
        speaker_off();
    if (fell != 0) {
        mouse_end();
        restore_screen_area(g_saved_area);
        drop_tanks();
        settle_after_shot();
        return 1;
    }
    return 0;
}

/* tank_settle_after_move (3667:06d1): lower the tank until it rests on at
 * least 4 pixels, with a click for each step. */
void tank_settle_after_move()
{
    int moved;
    struct player far *p;
    register int i, n;

    moved = 0;
    for (;;) {
        if (g_current_player->y == g_field_bottom)
            return;
        n = 0;
        for (i = -g_current_player->half_width; g_current_player->half_width >= i; i++)
            if ((*g_get_pixel)(g_current_player->x + i, g_current_player->y + 1) < 0x69)
                n++;
        if (n >= 4) {
            if (moved != 0)
                play_tone(20, 5);
            return;
        }
        moved = 1;
        play_tone(30, 0);
        erase_tank(g_current_player);
        g_current_player->f12 = 0;
        g_current_player->f14 = 0;
        g_current_player->y++;
        update_barrel(g_current_player);
        p = g_current_player;
        draw_tank(p, 1, 0);
    }
}
