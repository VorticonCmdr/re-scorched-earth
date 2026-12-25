/* dialog.h -- the windows and their widgets (Ghidra segment 4f19), for the
 * C++ modules. */
struct Widget {
    char _p00[2];
    int  enabled;                       /* +0x02 */
    int  (*is_enabled)();               /* +0x04 */
    char _p08[4];
    int  hotkey;                        /* +0x0c */
    int  value;                         /* +0x0e */
    char _p10[2];
    char *label;                        /* +0x12 */
    char *text;                         /* +0x16 */
    char _p1a[4];
    int  *positions;                    /* +0x1e: sliders and radio buttons */
    char _p22[0x26];
    int  x1, y1, x2, y2;                /* +0x48 */
};
struct Dialog {
    int  x1, y1, x2, y2;                /* +0x00 */
    int  count;                         /* +0x08: widgets */
    int  f0a;
    int  f0c;                           /* +0x0c */
    char _p0e[6];
    void (*on_draw)(Dialog *w);         /* +0x14 */
    int  (*after_action)(Dialog *w);    /* +0x18 */
    int  (*on_idle)();                  /* +0x1c */
    Widget *widgets[1];                 /* +0x20 */
};
typedef int (*Enabled)();
typedef int (*Action)(...);

extern Dialog *dialog_create(int x1, int y1, int x2, int y2);   /* 0x3f19:00e2 */
extern void dialog_center(Dialog *w, int x1, int y1, int x2, int y2);   /* 0x3f19:019c */
extern void dialog_destroy(Dialog *w);                          /* 0x3f19:024c */
extern void dialog_restore_background(Dialog *w);               /* 0x3f19:033b */
extern void dialog_redraw_parts(Dialog *w, int f);              /* 0x3f19:039f */
extern int  dialog_run(Dialog *w, int f);                       /* 0x3f19:045d */
extern int  dialog_ok();                                        /* 0x3f19:17d0 */
extern void widget_draw(Dialog *w, int i);                      /* 0x3f19:1951 */
extern int  label_hotkey(char *label);                          /* 0x3f19:2535 */
extern int  dialog_add_label(Dialog *w, int x, int y, const char *text, Enabled enabled);     /* 0x3f19:2577 */
extern int  dialog_add_key(Dialog *w, int key, Enabled enabled, int value, Action on_press);    /* 0x3f19:2862 */
extern int  dialog_add_click_area(Dialog *w, int x1, int y1, int x2, int y2,
                                  int (*on_click)(Dialog *w, int x, int y));    /* 0x3f19:298b */
extern int  dialog_add_button(Dialog *w, int x, int y, int cx, int cy, char *text,
                              Enabled enabled, int value, Action on_press);     /* 0x3f19:2a9b */
extern void dialog_center_widget(Dialog *w, int i);             /* 0x3f19:2c62 */
extern int  dialog_add_text_field(Dialog *w, int x, int y, char *label, Enabled enabled,
                                  char *text, int (*allowed)(int key), int length);     /* 0x3f19:30be */
extern int  dialog_add_key_field(Dialog *w, int x, int y, Enabled enabled, int key,
                                 int (*allowed)(int key));      /* 0x3f19:333b */
extern void dialog_fit_size(Dialog *w, int margin);             /* 0x3f19:36db */
extern void dialog_copy_rect(Dialog *w, Dialog *src);           /* 0x3f19:3781 */
extern void dialog_update_enabled(Dialog *w);                   /* 0x3f19:37bc */
extern int  dialog_add_radio(Dialog *w, int count, int *positions, char **names,
                             Enabled enabled, int value);       /* 0x3f19:3a81 */
extern void dialog_center_widget_exact(Dialog *w, int i);       /* 0x3f19:3d91 */
extern int  dialog_add_slider(Dialog *w, int count, int *positions, int y, Enabled enabled,
                              int value, char *label);          /* 0x3f19:3dfa */
extern void slider_animate_knob(int from, int to, int y);       /* 0x3f19:3fb1 */
extern void dialog_switch_to(Dialog *w);                        /* 0x3f19:466b */
extern void dialog_switch_to_redraw(Dialog *w);                 /* 0x3f19:467d */
extern void dialog_borrow_widget(Dialog *w, Dialog *src, int i);        /* 0x3f19:4695 */
extern void dialog_spread_widgets(Dialog *w, int *widgets, int count);  /* 0x3f19:4808 */
extern void dialog_push_key(int key);                           /* 0x3f19:4d6a */
extern int  dialog_close_action();                              /* 0x3f19:5c8d */
