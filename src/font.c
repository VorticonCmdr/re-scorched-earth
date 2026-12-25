/* font.c -- the built-in proportional font (EXE segment 4589, Ghidra 5571:0180).
 *
 *     BCC -c -ml -v font.c             (-N OFF)
 *
 * The glyph data (0x70e4-0x9501) is only declared here.
 */

extern unsigned char glyph_none[];      /* 0x70e4 */
extern unsigned char glyph_20[];    /* 0x70e5 */
extern unsigned char glyph_21[];    /* 0x7116 ! */
extern unsigned char glyph_22[];    /* 0x7123 " */
extern unsigned char glyph_23[];    /* 0x7124 # */
extern unsigned char glyph_24[];    /* 0x7161 $ */
extern unsigned char glyph_25[];    /* 0x719e % */
extern unsigned char glyph_26[];    /* 0x71e7 & */
extern unsigned char glyph_27[];    /* 0x7224 ' */
extern unsigned char glyph_28[];    /* 0x723d ( */
extern unsigned char glyph_29[];    /* 0x7262 ) */
extern unsigned char glyph_2a[];    /* 0x7287 */
extern unsigned char glyph_2b[];    /* 0x72c4 + */
extern unsigned char glyph_2c[];    /* 0x7301 , */
extern unsigned char glyph_2d[];    /* 0x7326 - */
extern unsigned char glyph_2e[];    /* 0x7363 . */
extern unsigned char glyph_2f[];    /* 0x737c */
extern unsigned char glyph_0[];     /* 0x73b9 */
extern unsigned char glyph_1[];     /* 0x73f6 */
extern unsigned char glyph_2[];     /* 0x7427 */
extern unsigned char glyph_3[];     /* 0x7464 */
extern unsigned char glyph_4[];     /* 0x74a1 */
extern unsigned char glyph_5[];     /* 0x74de */
extern unsigned char glyph_6[];     /* 0x751b */
extern unsigned char glyph_7[];     /* 0x7558 */
extern unsigned char glyph_8[];     /* 0x7595 */
extern unsigned char glyph_9[];     /* 0x75d2 */
extern unsigned char glyph_3a[];    /* 0x760f : */
extern unsigned char glyph_3b[];    /* 0x7628 ; */
extern unsigned char glyph_3c[];    /* 0x7641 < */
extern unsigned char glyph_3d[];    /* 0x7672 = */
extern unsigned char glyph_3e[];    /* 0x76af > */
extern unsigned char glyph_3f[];    /* 0x76e0 ? */
extern unsigned char glyph_40[];    /* 0x771d @ */
extern unsigned char glyph_A[];     /* 0x775a */
extern unsigned char glyph_B[];     /* 0x7797 */
extern unsigned char glyph_C[];     /* 0x77d4 */
extern unsigned char glyph_D[];     /* 0x7811 */
extern unsigned char glyph_E[];     /* 0x784e */
extern unsigned char glyph_F[];     /* 0x788b */
extern unsigned char glyph_G[];     /* 0x78c8 */
extern unsigned char glyph_H[];     /* 0x7905 */
extern unsigned char glyph_I[];     /* 0x7942 */
extern unsigned char glyph_J[];     /* 0x7967 */
extern unsigned char glyph_K[];     /* 0x79a4 */
extern unsigned char glyph_L[];     /* 0x79e1 */
extern unsigned char glyph_M[];     /* 0x7a1e */
extern unsigned char glyph_N[];     /* 0x7a5b */
extern unsigned char glyph_O[];     /* 0x7a98 */
extern unsigned char glyph_P[];     /* 0x7ad5 */
extern unsigned char glyph_Q[];     /* 0x7b12 */
extern unsigned char glyph_R[];     /* 0x7b4f */
extern unsigned char glyph_S[];     /* 0x7b8c */
extern unsigned char glyph_T[];     /* 0x7bc9 */
extern unsigned char glyph_U[];     /* 0x7c06 */
extern unsigned char glyph_V[];     /* 0x7c43 */
extern unsigned char glyph_W[];     /* 0x7c80 */
extern unsigned char glyph_X[];     /* 0x7cbd */
extern unsigned char glyph_Y[];     /* 0x7cfa */
extern unsigned char glyph_Z[];     /* 0x7d37 */
extern unsigned char glyph_5b[];    /* 0x7d74 [ */
extern unsigned char glyph_5c[];    /* 0x7d99 \ */
extern unsigned char glyph_5d[];    /* 0x7dd6 ] */
extern unsigned char glyph_5e[];    /* 0x7dfb ^ */
extern unsigned char glyph_5f[];    /* 0x7e38 _ */
extern unsigned char glyph_60[];    /* 0x7e75 ` */
extern unsigned char glyph_a[];     /* 0x7e9a */
extern unsigned char glyph_b[];     /* 0x7ed7 */
extern unsigned char glyph_c[];     /* 0x7f14 */
extern unsigned char glyph_d[];     /* 0x7f51 */
extern unsigned char glyph_e[];     /* 0x7f8e */
extern unsigned char glyph_f[];     /* 0x7fcb */
extern unsigned char glyph_g[];     /* 0x7ff0 */
extern unsigned char glyph_h[];     /* 0x802d */
extern unsigned char glyph_i[];     /* 0x806a */
extern unsigned char glyph_j[];     /* 0x808f */
extern unsigned char glyph_k[];     /* 0x80b4 */
extern unsigned char glyph_l[];     /* 0x80e5 */
extern unsigned char glyph_m[];     /* 0x810a */
extern unsigned char glyph_n[];     /* 0x8147 */
extern unsigned char glyph_o[];     /* 0x8184 */
extern unsigned char glyph_p[];     /* 0x81c1 */
extern unsigned char glyph_q[];     /* 0x81fe */
extern unsigned char glyph_r[];     /* 0x823b */
extern unsigned char glyph_s[];     /* 0x826c */
extern unsigned char glyph_t[];     /* 0x82a9 */
extern unsigned char glyph_u[];     /* 0x82ce */
extern unsigned char glyph_v[];     /* 0x830b */
extern unsigned char glyph_w[];     /* 0x8348 */
extern unsigned char glyph_x[];     /* 0x8385 */
extern unsigned char glyph_y[];     /* 0x83c2 */
extern unsigned char glyph_z[];     /* 0x83ff */
extern unsigned char glyph_7b[];    /* 0x843c { */
extern unsigned char glyph_7c[];    /* 0x846d | */
extern unsigned char glyph_7d[];    /* 0x847a } */
extern unsigned char glyph_7e[];    /* 0x84ab ~ */
extern unsigned char glyph_80[];    /* 0x84e8 */
extern unsigned char glyph_81[];    /* 0x8525 */
extern unsigned char glyph_82[];    /* 0x8562 */
extern unsigned char glyph_83[];    /* 0x859f */
extern unsigned char glyph_84[];    /* 0x85dc */
extern unsigned char glyph_85[];    /* 0x8619 */
extern unsigned char glyph_86[];    /* 0x8656 */
extern unsigned char glyph_87[];    /* 0x8693 */
extern unsigned char glyph_88[];    /* 0x86c4 */
extern unsigned char glyph_89[];    /* 0x8701 */
extern unsigned char glyph_8a[];    /* 0x873e */
extern unsigned char glyph_8b[];    /* 0x877b */
extern unsigned char glyph_8c[];    /* 0x87a0 */
extern unsigned char glyph_8d[];    /* 0x87dd */
extern unsigned char glyph_8e[];    /* 0x8802 */
extern unsigned char glyph_8f[];    /* 0x883f */
extern unsigned char glyph_90[];    /* 0x887c */
extern unsigned char glyph_91[];    /* 0x88b9 */
extern unsigned char glyph_92[];    /* 0x8926 */
extern unsigned char glyph_93[];    /* 0x8993 */
extern unsigned char glyph_94[];    /* 0x89d0 */
extern unsigned char glyph_95[];    /* 0x8a0d */
extern unsigned char glyph_96[];    /* 0x8a4a */
extern unsigned char glyph_97[];    /* 0x8a87 */
extern unsigned char glyph_98[];    /* 0x8ac4 */
extern unsigned char glyph_99[];    /* 0x8b01 */
extern unsigned char glyph_9a[];    /* 0x8b3e */
extern unsigned char glyph_9b[];    /* 0x8b7b */
extern unsigned char glyph_9c[];    /* 0x8bb8 */
extern unsigned char glyph_9d[];    /* 0x8c01 */
extern unsigned char glyph_9e[];    /* 0x8c56 */
extern unsigned char glyph_9f[];    /* 0x8cab */
extern unsigned char glyph_a0[];    /* 0x8d00 */
extern unsigned char glyph_a1[];    /* 0x8d3d */
extern unsigned char glyph_a2[];    /* 0x8d62 */
extern unsigned char glyph_a3[];    /* 0x8d9f */
extern unsigned char glyph_a4[];    /* 0x8ddc */
extern unsigned char glyph_a5[];    /* 0x8e19 */
extern unsigned char glyph_a6[];    /* 0x8e56 */
extern unsigned char glyph_a7[];    /* 0x8e93 */
extern unsigned char glyph_a8[];    /* 0x8ed0 */
extern unsigned char glyph_ab[];    /* 0x8f0d */
extern unsigned char glyph_ac[];    /* 0x8f56 */
extern unsigned char glyph_ad[];    /* 0x8f9f */
extern unsigned char glyph_e0[];    /* 0x8fac */
extern unsigned char glyph_e1[];    /* 0x8ff5 */
extern unsigned char glyph_e2[];    /* 0x9032 */
extern unsigned char glyph_e3[];    /* 0x9063 */
extern unsigned char glyph_e4[];    /* 0x90ac */
extern unsigned char glyph_e5[];    /* 0x90e9 */
extern unsigned char glyph_e6[];    /* 0x9132 */
extern unsigned char glyph_e7[];    /* 0x916f */
extern unsigned char glyph_e8[];    /* 0x91b8 */
extern unsigned char glyph_e9[];    /* 0x91f5 */
extern unsigned char glyph_ea[];    /* 0x9232 */
extern unsigned char glyph_eb[];    /* 0x926f */
extern unsigned char glyph_ec[];    /* 0x92a0 */
extern unsigned char glyph_ed[];    /* 0x92f5 */
extern unsigned char glyph_ee[];    /* 0x9332 */
extern unsigned char glyph_ef[];    /* 0x9363 */
extern unsigned char glyph_f1[];    /* 0x93a0 */
extern unsigned char glyph_f2[];    /* 0x93dd */
extern unsigned char glyph_f3[];    /* 0x941a */
extern unsigned char glyph_f8[];    /* 0x9457 */
extern unsigned char glyph_fc[];    /* 0x9488 */
extern unsigned char glyph_fd[];    /* 0x94c5 */

int  g_font_ready = 0;                  /* 0x94ea */
unsigned char *g_glyphs[256];           /* 0xf35a */

/* init_font (5571:0180): once */
void init_font()
{
    int i;

    if (g_font_ready != 0)
        return;
    g_font_ready = 1;
    for (i = 0; i < 256; i++)
        g_glyphs[i] = glyph_none;
    g_glyphs[' '] = glyph_20;
    g_glyphs['!'] = glyph_21;
    g_glyphs['"'] = glyph_22;
    g_glyphs['#'] = glyph_23;
    g_glyphs['$'] = glyph_24;
    g_glyphs['%'] = glyph_25;
    g_glyphs['&'] = glyph_26;
    g_glyphs['\''] = glyph_27;
    g_glyphs['('] = glyph_28;
    g_glyphs[')'] = glyph_29;
    g_glyphs['*'] = glyph_2a;
    g_glyphs['+'] = glyph_2b;
    g_glyphs[','] = glyph_2c;
    g_glyphs['-'] = glyph_2d;
    g_glyphs['.'] = glyph_2e;
    g_glyphs['/'] = glyph_2f;
    g_glyphs['0'] = glyph_0;
    g_glyphs['1'] = glyph_1;
    g_glyphs['2'] = glyph_2;
    g_glyphs['3'] = glyph_3;
    g_glyphs['4'] = glyph_4;
    g_glyphs['5'] = glyph_5;
    g_glyphs['6'] = glyph_6;
    g_glyphs['7'] = glyph_7;
    g_glyphs['8'] = glyph_8;
    g_glyphs['9'] = glyph_9;
    g_glyphs[':'] = glyph_3a;
    g_glyphs[';'] = glyph_3b;
    g_glyphs['<'] = glyph_3c;
    g_glyphs['='] = glyph_3d;
    g_glyphs['>'] = glyph_3e;
    g_glyphs['?'] = glyph_3f;
    g_glyphs['@'] = glyph_40;
    g_glyphs['A'] = glyph_A;
    g_glyphs['B'] = glyph_B;
    g_glyphs['C'] = glyph_C;
    g_glyphs['D'] = glyph_D;
    g_glyphs['E'] = glyph_E;
    g_glyphs['F'] = glyph_F;
    g_glyphs['G'] = glyph_G;
    g_glyphs['H'] = glyph_H;
    g_glyphs['I'] = glyph_I;
    g_glyphs['J'] = glyph_J;
    g_glyphs['K'] = glyph_K;
    g_glyphs['L'] = glyph_L;
    g_glyphs['M'] = glyph_M;
    g_glyphs['N'] = glyph_N;
    g_glyphs['O'] = glyph_O;
    g_glyphs['P'] = glyph_P;
    g_glyphs['Q'] = glyph_Q;
    g_glyphs['R'] = glyph_R;
    g_glyphs['S'] = glyph_S;
    g_glyphs['T'] = glyph_T;
    g_glyphs['U'] = glyph_U;
    g_glyphs['V'] = glyph_V;
    g_glyphs['W'] = glyph_W;
    g_glyphs['X'] = glyph_X;
    g_glyphs['Y'] = glyph_Y;
    g_glyphs['Z'] = glyph_Z;
    g_glyphs['['] = glyph_5b;
    g_glyphs['\\'] = glyph_5c;
    g_glyphs[']'] = glyph_5d;
    g_glyphs['^'] = glyph_5e;
    g_glyphs['_'] = glyph_5f;
    g_glyphs['`'] = glyph_60;
    g_glyphs['a'] = glyph_a;
    g_glyphs['b'] = glyph_b;
    g_glyphs['c'] = glyph_c;
    g_glyphs['d'] = glyph_d;
    g_glyphs['e'] = glyph_e;
    g_glyphs['f'] = glyph_f;
    g_glyphs['g'] = glyph_g;
    g_glyphs['h'] = glyph_h;
    g_glyphs['i'] = glyph_i;
    g_glyphs['j'] = glyph_j;
    g_glyphs['k'] = glyph_k;
    g_glyphs['l'] = glyph_l;
    g_glyphs['m'] = glyph_m;
    g_glyphs['n'] = glyph_n;
    g_glyphs['o'] = glyph_o;
    g_glyphs['p'] = glyph_p;
    g_glyphs['q'] = glyph_q;
    g_glyphs['r'] = glyph_r;
    g_glyphs['s'] = glyph_s;
    g_glyphs['t'] = glyph_t;
    g_glyphs['u'] = glyph_u;
    g_glyphs['v'] = glyph_v;
    g_glyphs['w'] = glyph_w;
    g_glyphs['x'] = glyph_x;
    g_glyphs['y'] = glyph_y;
    g_glyphs['z'] = glyph_z;
    g_glyphs['{'] = glyph_7b;
    g_glyphs['|'] = glyph_7c;
    g_glyphs['}'] = glyph_7d;
    g_glyphs['~'] = glyph_7e;
    g_glyphs[0x80] = glyph_80;
    g_glyphs[0x81] = glyph_81;
    g_glyphs[0x82] = glyph_82;
    g_glyphs[0x83] = glyph_83;
    g_glyphs[0x84] = glyph_84;
    g_glyphs[0x85] = glyph_85;
    g_glyphs[0x86] = glyph_86;
    g_glyphs[0x87] = glyph_87;
    g_glyphs[0x88] = glyph_88;
    g_glyphs[0x89] = glyph_89;
    g_glyphs[0x8a] = glyph_8a;
    g_glyphs[0x8b] = glyph_8b;
    g_glyphs[0x8c] = glyph_8c;
    g_glyphs[0x8d] = glyph_8d;
    g_glyphs[0x8e] = glyph_8e;
    g_glyphs[0x8f] = glyph_8f;
    g_glyphs[0x90] = glyph_90;
    g_glyphs[0x91] = glyph_91;
    g_glyphs[0x92] = glyph_92;
    g_glyphs[0x93] = glyph_93;
    g_glyphs[0x94] = glyph_94;
    g_glyphs[0x95] = glyph_95;
    g_glyphs[0x96] = glyph_96;
    g_glyphs[0x97] = glyph_97;
    g_glyphs[0x98] = glyph_98;
    g_glyphs[0x99] = glyph_99;
    g_glyphs[0x9a] = glyph_9a;
    g_glyphs[0x9b] = glyph_9b;
    g_glyphs[0x9c] = glyph_9c;
    g_glyphs[0x9d] = glyph_9d;
    g_glyphs[0x9e] = glyph_9e;
    g_glyphs[0x9f] = glyph_9f;
    g_glyphs[0xa0] = glyph_a0;
    g_glyphs[0xa1] = glyph_a1;
    g_glyphs[0xa2] = glyph_a2;
    g_glyphs[0xa3] = glyph_a3;
    g_glyphs[0xa4] = glyph_a4;
    g_glyphs[0xa5] = glyph_a5;
    g_glyphs[0xa6] = glyph_a6;
    g_glyphs[0xa7] = glyph_a7;
    g_glyphs[0xa8] = glyph_a8;
    g_glyphs[0xab] = glyph_ab;
    g_glyphs[0xac] = glyph_ac;
    g_glyphs[0xad] = glyph_ad;
    g_glyphs[0xe0] = glyph_e0;
    g_glyphs[0xe1] = glyph_e1;
    g_glyphs[0xe2] = glyph_e2;
    g_glyphs[0xe3] = glyph_e3;
    g_glyphs[0xe4] = glyph_e4;
    g_glyphs[0xe5] = glyph_e5;
    g_glyphs[0xe6] = glyph_e6;
    g_glyphs[0xe7] = glyph_e7;
    g_glyphs[0xe8] = glyph_e8;
    g_glyphs[0xe9] = glyph_e9;
    g_glyphs[0xea] = glyph_ea;
    g_glyphs[0xeb] = glyph_eb;
    g_glyphs[0xec] = glyph_ec;
    g_glyphs[0xed] = glyph_ed;
    g_glyphs[0xee] = glyph_ee;
    g_glyphs[0xef] = glyph_ef;
    g_glyphs[0xf1] = glyph_f1;
    g_glyphs[0xf2] = glyph_f2;
    g_glyphs[0xf3] = glyph_f3;
    g_glyphs[0xf8] = glyph_f8;
    g_glyphs[0xfc] = glyph_fc;
    g_glyphs[0xfd] = glyph_fd;
    return;
}
