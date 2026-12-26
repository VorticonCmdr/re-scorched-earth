/* font.c -- the built-in proportional font (EXE segment 4589, Ghidra 5571:0180).
 *
 *     BCC -c -ml -v font.c             (-N OFF)
 *
 * The glyph data (0x70e4-0x9501) is only declared here.
 */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern int  g_draw_color;               /* 0x6e2a */
extern int  g_color_disabled;           /* 0xef24 */
extern int  g_color_white;              /* 0xef26 */
extern int  g_color_panel;              /* 0xef28 */
extern int  g_color_grey45;             /* 0xef2a */
extern int  g_color_black;              /* 0xef2c */
extern int  g_color_shadow_edge;        /* 0xef32 */
extern int  g_screen_right;             /* 0xef3e */
extern void (*g_put_pixel)(int x, int y, int color);            /* 0xeef4 */
extern void draw_raised_box(int x, int y, int width, int height, int color);    /* 0x3dab:000b */
extern void debug_printf(char *fmt, ...);                       /* 0x3e60:000d */
extern void set_draw_color(int color);                          /* 0x3ea1:028f */

extern char glyph_none[];      /* 0x70e4 */
extern char glyph_20[];    /* 0x70e5 */
extern char glyph_21[];    /* 0x7116 ! */
extern char glyph_22[];    /* 0x7123 " */
extern char glyph_23[];    /* 0x7124 # */
extern char glyph_24[];    /* 0x7161 $ */
extern char glyph_25[];    /* 0x719e % */
extern char glyph_26[];    /* 0x71e7 & */
extern char glyph_27[];    /* 0x7224 ' */
extern char glyph_28[];    /* 0x723d ( */
extern char glyph_29[];    /* 0x7262 ) */
extern char glyph_2a[];    /* 0x7287 */
extern char glyph_2b[];    /* 0x72c4 + */
extern char glyph_2c[];    /* 0x7301 , */
extern char glyph_2d[];    /* 0x7326 - */
extern char glyph_2e[];    /* 0x7363 . */
extern char glyph_2f[];    /* 0x737c */
extern char glyph_0[];     /* 0x73b9 */
extern char glyph_1[];     /* 0x73f6 */
extern char glyph_2[];     /* 0x7427 */
extern char glyph_3[];     /* 0x7464 */
extern char glyph_4[];     /* 0x74a1 */
extern char glyph_5[];     /* 0x74de */
extern char glyph_6[];     /* 0x751b */
extern char glyph_7[];     /* 0x7558 */
extern char glyph_8[];     /* 0x7595 */
extern char glyph_9[];     /* 0x75d2 */
extern char glyph_3a[];    /* 0x760f : */
extern char glyph_3b[];    /* 0x7628 ; */
extern char glyph_3c[];    /* 0x7641 < */
extern char glyph_3d[];    /* 0x7672 = */
extern char glyph_3e[];    /* 0x76af > */
extern char glyph_3f[];    /* 0x76e0 ? */
extern char glyph_40[];    /* 0x771d @ */
extern char glyph_A[];     /* 0x775a */
extern char glyph_B[];     /* 0x7797 */
extern char glyph_C[];     /* 0x77d4 */
extern char glyph_D[];     /* 0x7811 */
extern char glyph_E[];     /* 0x784e */
extern char glyph_F[];     /* 0x788b */
extern char glyph_G[];     /* 0x78c8 */
extern char glyph_H[];     /* 0x7905 */
extern char glyph_I[];     /* 0x7942 */
extern char glyph_J[];     /* 0x7967 */
extern char glyph_K[];     /* 0x79a4 */
extern char glyph_L[];     /* 0x79e1 */
extern char glyph_M[];     /* 0x7a1e */
extern char glyph_N[];     /* 0x7a5b */
extern char glyph_O[];     /* 0x7a98 */
extern char glyph_P[];     /* 0x7ad5 */
extern char glyph_Q[];     /* 0x7b12 */
extern char glyph_R[];     /* 0x7b4f */
extern char glyph_S[];     /* 0x7b8c */
extern char glyph_T[];     /* 0x7bc9 */
extern char glyph_U[];     /* 0x7c06 */
extern char glyph_V[];     /* 0x7c43 */
extern char glyph_W[];     /* 0x7c80 */
extern char glyph_X[];     /* 0x7cbd */
extern char glyph_Y[];     /* 0x7cfa */
extern char glyph_Z[];     /* 0x7d37 */
extern char glyph_5b[];    /* 0x7d74 [ */
extern char glyph_5c[];    /* 0x7d99 \ */
extern char glyph_5d[];    /* 0x7dd6 ] */
extern char glyph_5e[];    /* 0x7dfb ^ */
extern char glyph_5f[];    /* 0x7e38 _ */
extern char glyph_60[];    /* 0x7e75 ` */
extern char glyph_a[];     /* 0x7e9a */
extern char glyph_b[];     /* 0x7ed7 */
extern char glyph_c[];     /* 0x7f14 */
extern char glyph_d[];     /* 0x7f51 */
extern char glyph_e[];     /* 0x7f8e */
extern char glyph_f[];     /* 0x7fcb */
extern char glyph_g[];     /* 0x7ff0 */
extern char glyph_h[];     /* 0x802d */
extern char glyph_i[];     /* 0x806a */
extern char glyph_j[];     /* 0x808f */
extern char glyph_k[];     /* 0x80b4 */
extern char glyph_l[];     /* 0x80e5 */
extern char glyph_m[];     /* 0x810a */
extern char glyph_n[];     /* 0x8147 */
extern char glyph_o[];     /* 0x8184 */
extern char glyph_p[];     /* 0x81c1 */
extern char glyph_q[];     /* 0x81fe */
extern char glyph_r[];     /* 0x823b */
extern char glyph_s[];     /* 0x826c */
extern char glyph_t[];     /* 0x82a9 */
extern char glyph_u[];     /* 0x82ce */
extern char glyph_v[];     /* 0x830b */
extern char glyph_w[];     /* 0x8348 */
extern char glyph_x[];     /* 0x8385 */
extern char glyph_y[];     /* 0x83c2 */
extern char glyph_z[];     /* 0x83ff */
extern char glyph_7b[];    /* 0x843c { */
extern char glyph_7c[];    /* 0x846d | */
extern char glyph_7d[];    /* 0x847a } */
extern char glyph_7e[];    /* 0x84ab ~ */
extern char glyph_80[];    /* 0x84e8 */
extern char glyph_81[];    /* 0x8525 */
extern char glyph_82[];    /* 0x8562 */
extern char glyph_83[];    /* 0x859f */
extern char glyph_84[];    /* 0x85dc */
extern char glyph_85[];    /* 0x8619 */
extern char glyph_86[];    /* 0x8656 */
extern char glyph_87[];    /* 0x8693 */
extern char glyph_88[];    /* 0x86c4 */
extern char glyph_89[];    /* 0x8701 */
extern char glyph_8a[];    /* 0x873e */
extern char glyph_8b[];    /* 0x877b */
extern char glyph_8c[];    /* 0x87a0 */
extern char glyph_8d[];    /* 0x87dd */
extern char glyph_8e[];    /* 0x8802 */
extern char glyph_8f[];    /* 0x883f */
extern char glyph_90[];    /* 0x887c */
extern char glyph_91[];    /* 0x88b9 */
extern char glyph_92[];    /* 0x8926 */
extern char glyph_93[];    /* 0x8993 */
extern char glyph_94[];    /* 0x89d0 */
extern char glyph_95[];    /* 0x8a0d */
extern char glyph_96[];    /* 0x8a4a */
extern char glyph_97[];    /* 0x8a87 */
extern char glyph_98[];    /* 0x8ac4 */
extern char glyph_99[];    /* 0x8b01 */
extern char glyph_9a[];    /* 0x8b3e */
extern char glyph_9b[];    /* 0x8b7b */
extern char glyph_9c[];    /* 0x8bb8 */
extern char glyph_9d[];    /* 0x8c01 */
extern char glyph_9e[];    /* 0x8c56 */
extern char glyph_9f[];    /* 0x8cab */
extern char glyph_a0[];    /* 0x8d00 */
extern char glyph_a1[];    /* 0x8d3d */
extern char glyph_a2[];    /* 0x8d62 */
extern char glyph_a3[];    /* 0x8d9f */
extern char glyph_a4[];    /* 0x8ddc */
extern char glyph_a5[];    /* 0x8e19 */
extern char glyph_a6[];    /* 0x8e56 */
extern char glyph_a7[];    /* 0x8e93 */
extern char glyph_a8[];    /* 0x8ed0 */
extern char glyph_ab[];    /* 0x8f0d */
extern char glyph_ac[];    /* 0x8f56 */
extern char glyph_ad[];    /* 0x8f9f */
extern char glyph_e0[];    /* 0x8fac */
extern char glyph_e1[];    /* 0x8ff5 */
extern char glyph_e2[];    /* 0x9032 */
extern char glyph_e3[];    /* 0x9063 */
extern char glyph_e4[];    /* 0x90ac */
extern char glyph_e5[];    /* 0x90e9 */
extern char glyph_e6[];    /* 0x9132 */
extern char glyph_e7[];    /* 0x916f */
extern char glyph_e8[];    /* 0x91b8 */
extern char glyph_e9[];    /* 0x91f5 */
extern char glyph_ea[];    /* 0x9232 */
extern char glyph_eb[];    /* 0x926f */
extern char glyph_ec[];    /* 0x92a0 */
extern char glyph_ed[];    /* 0x92f5 */
extern char glyph_ee[];    /* 0x9332 */
extern char glyph_ef[];    /* 0x9363 */
extern char glyph_f1[];    /* 0x93a0 */
extern char glyph_f2[];    /* 0x93dd */
extern char glyph_f3[];    /* 0x941a */
extern char glyph_f8[];    /* 0x9457 */
extern char glyph_fc[];    /* 0x9488 */
extern char glyph_fd[];    /* 0x94c5 */

int  g_mark_hotkeys = 1;                /* 0x70e2 */
int  g_font_ready = 0;                  /* 0x94ea */
int  g_hotkey_color;                    /* 0xf2d8 */
char g_font_buffer[128];                /* 0xf2da */
char *g_font[256];           /* 0xf35a */

/* init_font (5571:0180): once */
void init_font(void)
{
    int i;

    if (g_font_ready != 0)
        return;
    g_font_ready = 1;
    for (i = 0; i < 256; i++)
        g_font[i] = glyph_none;
    g_font[' '] = glyph_20;
    g_font['!'] = glyph_21;
    g_font['"'] = glyph_22;
    g_font['#'] = glyph_23;
    g_font['$'] = glyph_24;
    g_font['%'] = glyph_25;
    g_font['&'] = glyph_26;
    g_font['\''] = glyph_27;
    g_font['('] = glyph_28;
    g_font[')'] = glyph_29;
    g_font['*'] = glyph_2a;
    g_font['+'] = glyph_2b;
    g_font[','] = glyph_2c;
    g_font['-'] = glyph_2d;
    g_font['.'] = glyph_2e;
    g_font['/'] = glyph_2f;
    g_font['0'] = glyph_0;
    g_font['1'] = glyph_1;
    g_font['2'] = glyph_2;
    g_font['3'] = glyph_3;
    g_font['4'] = glyph_4;
    g_font['5'] = glyph_5;
    g_font['6'] = glyph_6;
    g_font['7'] = glyph_7;
    g_font['8'] = glyph_8;
    g_font['9'] = glyph_9;
    g_font[':'] = glyph_3a;
    g_font[';'] = glyph_3b;
    g_font['<'] = glyph_3c;
    g_font['='] = glyph_3d;
    g_font['>'] = glyph_3e;
    g_font['?'] = glyph_3f;
    g_font['@'] = glyph_40;
    g_font['A'] = glyph_A;
    g_font['B'] = glyph_B;
    g_font['C'] = glyph_C;
    g_font['D'] = glyph_D;
    g_font['E'] = glyph_E;
    g_font['F'] = glyph_F;
    g_font['G'] = glyph_G;
    g_font['H'] = glyph_H;
    g_font['I'] = glyph_I;
    g_font['J'] = glyph_J;
    g_font['K'] = glyph_K;
    g_font['L'] = glyph_L;
    g_font['M'] = glyph_M;
    g_font['N'] = glyph_N;
    g_font['O'] = glyph_O;
    g_font['P'] = glyph_P;
    g_font['Q'] = glyph_Q;
    g_font['R'] = glyph_R;
    g_font['S'] = glyph_S;
    g_font['T'] = glyph_T;
    g_font['U'] = glyph_U;
    g_font['V'] = glyph_V;
    g_font['W'] = glyph_W;
    g_font['X'] = glyph_X;
    g_font['Y'] = glyph_Y;
    g_font['Z'] = glyph_Z;
    g_font['['] = glyph_5b;
    g_font['\\'] = glyph_5c;
    g_font[']'] = glyph_5d;
    g_font['^'] = glyph_5e;
    g_font['_'] = glyph_5f;
    g_font['`'] = glyph_60;
    g_font['a'] = glyph_a;
    g_font['b'] = glyph_b;
    g_font['c'] = glyph_c;
    g_font['d'] = glyph_d;
    g_font['e'] = glyph_e;
    g_font['f'] = glyph_f;
    g_font['g'] = glyph_g;
    g_font['h'] = glyph_h;
    g_font['i'] = glyph_i;
    g_font['j'] = glyph_j;
    g_font['k'] = glyph_k;
    g_font['l'] = glyph_l;
    g_font['m'] = glyph_m;
    g_font['n'] = glyph_n;
    g_font['o'] = glyph_o;
    g_font['p'] = glyph_p;
    g_font['q'] = glyph_q;
    g_font['r'] = glyph_r;
    g_font['s'] = glyph_s;
    g_font['t'] = glyph_t;
    g_font['u'] = glyph_u;
    g_font['v'] = glyph_v;
    g_font['w'] = glyph_w;
    g_font['x'] = glyph_x;
    g_font['y'] = glyph_y;
    g_font['z'] = glyph_z;
    g_font['{'] = glyph_7b;
    g_font['|'] = glyph_7c;
    g_font['}'] = glyph_7d;
    g_font['~'] = glyph_7e;
    g_font[0x80] = glyph_80;
    g_font[0x81] = glyph_81;
    g_font[0x82] = glyph_82;
    g_font[0x83] = glyph_83;
    g_font[0x84] = glyph_84;
    g_font[0x85] = glyph_85;
    g_font[0x86] = glyph_86;
    g_font[0x87] = glyph_87;
    g_font[0x88] = glyph_88;
    g_font[0x89] = glyph_89;
    g_font[0x8a] = glyph_8a;
    g_font[0x8b] = glyph_8b;
    g_font[0x8c] = glyph_8c;
    g_font[0x8d] = glyph_8d;
    g_font[0x8e] = glyph_8e;
    g_font[0x8f] = glyph_8f;
    g_font[0x90] = glyph_90;
    g_font[0x91] = glyph_91;
    g_font[0x92] = glyph_92;
    g_font[0x93] = glyph_93;
    g_font[0x94] = glyph_94;
    g_font[0x95] = glyph_95;
    g_font[0x96] = glyph_96;
    g_font[0x97] = glyph_97;
    g_font[0x98] = glyph_98;
    g_font[0x99] = glyph_99;
    g_font[0x9a] = glyph_9a;
    g_font[0x9b] = glyph_9b;
    g_font[0x9c] = glyph_9c;
    g_font[0x9d] = glyph_9d;
    g_font[0x9e] = glyph_9e;
    g_font[0x9f] = glyph_9f;
    g_font[0xa0] = glyph_a0;
    g_font[0xa1] = glyph_a1;
    g_font[0xa2] = glyph_a2;
    g_font[0xa3] = glyph_a3;
    g_font[0xa4] = glyph_a4;
    g_font[0xa5] = glyph_a5;
    g_font[0xa6] = glyph_a6;
    g_font[0xa7] = glyph_a7;
    g_font[0xa8] = glyph_a8;
    g_font[0xab] = glyph_ab;
    g_font[0xac] = glyph_ac;
    g_font[0xad] = glyph_ad;
    g_font[0xe0] = glyph_e0;
    g_font[0xe1] = glyph_e1;
    g_font[0xe2] = glyph_e2;
    g_font[0xe3] = glyph_e3;
    g_font[0xe4] = glyph_e4;
    g_font[0xe5] = glyph_e5;
    g_font[0xe6] = glyph_e6;
    g_font[0xe7] = glyph_e7;
    g_font[0xe8] = glyph_e8;
    g_font[0xe9] = glyph_e9;
    g_font[0xea] = glyph_ea;
    g_font[0xeb] = glyph_eb;
    g_font[0xec] = glyph_ec;
    g_font[0xed] = glyph_ed;
    g_font[0xee] = glyph_ee;
    g_font[0xef] = glyph_ef;
    g_font[0xf1] = glyph_f1;
    g_font[0xf2] = glyph_f2;
    g_font[0xf3] = glyph_f3;
    g_font[0xf8] = glyph_f8;
    g_font[0xfc] = glyph_fc;
    g_font[0xfd] = glyph_fd;
    return;
}

/* set_hotkey_color (5589:0679) */
void set_hotkey_color(int color)
{
    g_hotkey_color = color;
}

/* draw_text (5589:0684): printf in the built-in font. ~ marks the hotkey, and
 * @ draws the next character as a key. */
void draw_text(int x, int y, char *fmt, ...)
{
    char *p, *g;
    int px, color, c;
    va_list ap;
    register int row, col;

    va_start(ap, fmt);
    vsprintf(g_font_buffer, fmt, ap);
    if (strlen(g_font_buffer) >= 128)
        debug_printf("Buffer passed to dotext too long!\n");
    init_font();
    color = g_draw_color;
    px = x;
    for (p = g_font_buffer; *p != 0; p++) {
        c = (unsigned char)*p;
        if (c == '~') {
            if (g_draw_color == 152 && g_mark_hotkeys != 0)
                color = g_hotkey_color;
        } else if (c == '@') {
            int left;

            c = *++p;
            g = g_font[c] + 1;
            draw_raised_box(px, y - 2, 14, 14, g_color_panel);
            left = ((14 - *g_font[c]) >> 1) + px + 1;
            for (row = 0; row < 12; row++)
                for (col = 0; col < *g_font[c]; col++) {
                    if (*g != 0)
                        (*g_put_pixel)(left + col, y + row, color);
                    g++;
                }
            px += 18;
            if (px > g_screen_right - 10)
                return;
            color = g_draw_color;
        } else {
            g = g_font[c] + 1;
            for (row = 0; row < 12; row++)
                for (col = 0; col < *g_font[c]; col++) {
                    if (*g != 0)
                        (*g_put_pixel)(px + col, y + row, color);
                    g++;
                }
            px += *g_font[c] + 1;
            if (px > g_screen_right - 10)
                return;
            color = g_draw_color;
        }
    }
    return;
}

/* glyph_pixel (5589:085c) */
int glyph_pixel(int x, int y, char *g)
{
    if (x < 0 || y < 0)
        return 0;
    if (*g <= x || y >= 12)
        return 0;
    return g[*g * y + x + 1];
}

/* smooth_big_pixel (5589:08a1): fills one quarter of an empty double pixel
 * that lies in a corner of the character */
void smooth_big_pixel(int px, int py, char *g, int x, int y)
{
    int side[4], i, count;

    side[0] = glyph_pixel(x, y - 1, g);
    side[1] = glyph_pixel(x + 1, y, g);
    side[2] = glyph_pixel(x, y + 1, g);
    side[3] = glyph_pixel(x - 1, y, g);
    for (i = 0, count = 0; i < 4; i++)
        if (side[i] != 0)
            count++;
    if (count != 2)
        return;
    if (side[0] != 0 && side[1] != 0 && glyph_pixel(x + 1, y - 1, g) == 0)
        (*g_put_pixel)(px + 1, py, g_draw_color);
    else if (side[1] != 0 && side[2] != 0 && glyph_pixel(x + 1, y + 1, g) == 0)
        (*g_put_pixel)(px + 1, py + 1, g_draw_color);
    else if (side[2] != 0 && side[3] != 0 && glyph_pixel(x - 1, y + 1, g) == 0)
        (*g_put_pixel)(px, py + 1, g_draw_color);
    else if (side[3] != 0 && side[0] != 0 && glyph_pixel(x - 1, y - 1, g) == 0)
        (*g_put_pixel)(px, py, g_draw_color);
    return;
}

/* font_has_char (5589:0a1f) */
int font_has_char(int c)
{
    init_font();
    if (c > 255)
        return 0;
    return (int)*g_font[c] > 0;
}

/* draw_big_text (5589:0a51): double size */
void draw_big_text(int x, int y, char *s)
{
    char *p, *g;
    int px, c, row, col;

    init_font();
    px = x;
    for (p = s; *p != 0; p++) {
        c = (unsigned char)*p;
        g = g_font[c] + 1;
        for (row = 0; row < 12; row++)
            for (col = 0; col < *g_font[c]; col++) {
                if (*g != 0) {
                    (*g_put_pixel)(col * 2 + px, row * 2 + y, g_draw_color);
                    (*g_put_pixel)(col * 2 + px, row * 2 + y + 1, g_draw_color);
                    (*g_put_pixel)(col * 2 + px + 1, row * 2 + y, g_draw_color);
                    (*g_put_pixel)(col * 2 + px + 1, row * 2 + y + 1, g_draw_color);
                } else
                    smooth_big_pixel(col * 2 + px, row * 2 + y, g_font[c], col, row);
                g++;
            }
        px += (*g_font[c] + 1) * 2;
    }
    return;
}

/* text_width (5589:0b87) */
int text_width(char *s)
{
    char *p;
    int width, c;

    width = 0;
    init_font();
    for (p = s; *p != 0; p++) {
        c = (unsigned char)*p;
        if (c != '~')
            width += *g_font[c] + 1;
    }
    return width;
}

/* walk_text_pixels (5589:0bd4) */
void walk_text_pixels(char *s, void (*fn)(int x, int y))
{
    char *p;
    int px, c;
    char *g;
    int row, col;

    init_font();
    px = 0;
    for (p = s; *p != 0; p++) {
        c = (unsigned char)*p;
        g = g_font[c] + 1;
        for (row = 0; row < 12; row++)
            for (col = 0; col < *g_font[c]; col++) {
                if (*g != 0)
                    (*fn)(px + col, row);
                g++;
            }
        px += *g_font[c] + 1;
    }
}

/* draw_title_text (5589:0c6d) */
void draw_title_text(int x, int y, char *s)
{
    set_draw_color(g_color_black);
    draw_big_text(x, y, s);
    set_draw_color(g_color_shadow_edge);
    draw_big_text(x + 1, y + 1, s);
    set_draw_color(g_color_disabled);
    draw_big_text(x + 2, y + 2, s);
    set_draw_color(g_color_grey45);
    draw_big_text(x + 3, y + 3, s);
    set_draw_color(g_color_white);
    draw_big_text(x + 4, y + 4, s);
    return;
}
