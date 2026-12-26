/* keyboard.c -- keyboard hook / queue / polling (Ghidra segment 31e6).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v keyboard.c      (this module HAS the stack check -> -N on)
 *
 * kb_isr (31e6:012e) has no entry in the symbol list: it is only reached
 * through interrupt 9.
 */



typedef int (*kb_hook_fn)();

unsigned *g_bios_key_head = (unsigned *)0x0040001aL; /* 0x5026: 0040:001a */
unsigned *g_bios_key_tail = (unsigned *)0x0040001cL; /* 0x502a: 0040:001c */
int cfg_bios_keyboard = 0;              /* 0x502e */
int g_kb_mode = 2;                      /* 0x5030: 1 = queue, 2 = keys held down */
int g_kb_head = 0;                      /* 0x5032 */
int g_kb_tail = 0;                      /* 0x5034 */
void interrupt (*g_old_int9)();         /* 0xd0ae */
int g_key_modifiers;                    /* 0xd0b2 */
kb_hook_fn g_kb_hook;                   /* 0xd0b4: far fn every key passes through */
int g_last_scan;                        /* 0xd0b8 */
int g_key_owner[128];                   /* 0xd0ba */
int *g_kb_player_keys;                  /* 0xd1ba */
int g_key_down[128];                    /* 0xd1be */
int g_kb_scans[128];                    /* 0xd2be */
int g_kb_mods[128];                     /* 0xd3be */

/* kb_set_hook (31e6:0006): install a new key-filter hook and return the
 * previous one. */
kb_hook_fn kb_set_hook(newfn)
kb_hook_fn newfn;
{
    kb_hook_fn old;

    old = g_kb_hook;
    g_kb_hook = newfn;
    return old;
}

#include <dos.h>

#define NO_KEY  0x80


extern int  (*g_raw_key_fn)();          /* 0xf056 */
extern int  (*g_menu_get_key)();        /* 0x6ff6 */

extern void memset();                   /* 0:4d51 */
extern int  kbhit();                    /* 0:9c93 */
extern int  getch();                    /* 0:9b57 */
extern int  atexit();                   /* 0:1577 */
extern int  key_to_scancode();          /* 0x465a:0003 */
extern int  scancode_to_char();         /* 0x465a:0013 */

/* kb_set_mode (31e6:0039): returns the previous mode */
int kb_set_mode(mode)
int mode;
{
    int old;

    old = g_kb_mode;
    if (mode != g_kb_mode) {
        g_kb_mode = mode;
        switch (g_kb_mode) {
        case 1:
            g_kb_head = g_kb_tail = 0;
            break;
        case 0:
            break;
        case 2:
            memset(g_key_down, 0, sizeof(g_key_down));
            break;
        }
    }
    return old;
}

/* kb_queue_put (31e6:0096): dropped if the queue is full */
void kb_queue_put(scan, mods)
int scan, mods;
{
    int next;

    next = g_kb_tail + 1;
    if (next >= 128)
        next = 0;
    if (next != g_kb_head) {
        g_kb_scans[g_kb_tail] = scan;
        g_kb_mods[g_kb_tail] = mods;
        g_kb_tail = next;
    }
    return;
}

/* kb_queue_get (31e6:00da) */
int kb_queue_get(scan, mods)
int *scan, *mods;
{
    int next;

    if (g_kb_head == g_kb_tail)
        return 0;
    *scan = g_kb_scans[g_kb_head];
    *mods = g_kb_mods[g_kb_head];
    next = g_kb_head + 1;
    if (next >= 128)
        next = 0;
    g_kb_head = next;
    return 1;
}

/* kb_isr (31e6:012e): interrupt 9; also empties the BIOS key buffer */
void interrupt kb_isr()
{
    register int scan;

    scan = inportb(0x60);
    g_key_modifiers = peekb(0x40, 0x17);
    *g_bios_key_head = *g_bios_key_tail;
    if (scan != g_last_scan) {
        g_last_scan = scan;
        switch (g_kb_mode) {
        case 2:
            if (scan > 0x7f) {
                g_key_down[scan & 0x7f] = 0;
                if (g_kb_player_keys != 0
                    && g_kb_player_keys[g_key_owner[scan & 0x7f]] == (scan & 0x7f))
                    g_kb_player_keys[g_key_owner[scan & 0x7f]] = 0;
            } else {
                g_key_down[scan] = 1;
                if (g_kb_player_keys != 0)
                    g_kb_player_keys[g_key_owner[scan]] = scan;
            }
            break;
        case 1:
            if (scan < 0x80)
                kb_queue_put(scan, g_key_modifiers);
            break;
        }
    }
    (*g_old_int9)();
    return;
}

/* kb_poll_scan (31e6:0220): scan code, or 80h for none */
int kb_poll_scan()
{
    int scan, mods;
    register int key;

    mods = g_key_modifiers;
    if (cfg_bios_keyboard != 0) {
        if (kbhit() == 0)
            return NO_KEY;
        key = getch();
        if (key == 0)
            key = getch() + 0x100;
        scan = key_to_scancode(key);
        if (scan == 0)
            return NO_KEY;
    } else {
        switch (g_kb_mode) {
        case 0:
        case 2:
            scan = g_last_scan;
            if (scan > 0x7f)
                return NO_KEY;
            break;
        case 1:
            if (kb_queue_get(&scan, &mods) == 0)
                return NO_KEY;
            break;
        }
    }
    if (g_kb_hook != 0)
        scan = (*g_kb_hook)(scan, mods);
    return scan;
}

/* kb_poll_key (31e6:02d1): scan code and shift state; 0 if no key */
int kb_poll_key(pscan, pmods)
int *pscan, *pmods;
{
    int scan, mods;
    register int key;

    if (cfg_bios_keyboard != 0) {
        if (kbhit() == 0)
            return 0;
        key = getch();
        if (key == 0)
            key = getch() + 0x100;
        scan = key_to_scancode(key);
        if (scan == 0)
            return 0;
        mods = peekb(0x40, 0x17);
    } else {
        switch (g_kb_mode) {
        case 0:
        case 2:
            if (g_last_scan > 0x7f)
                return 0;
            scan = g_last_scan;
            mods = g_key_modifiers;
            break;
        case 1:
            if (kb_queue_get(&scan, &mods) == 0)
                return 0;
            break;
        }
    }
    if (g_kb_hook != 0) {
        scan = (*g_kb_hook)(scan, mods);
        if (scan == NO_KEY)
            return 0;
    }
    *pscan = scan;
    *pmods = mods;
    return 1;
}

/* kb_poll_ascii (31e6:03ab): next key that has a character, or 0 */
int kb_poll_ascii()
{
    int scan, mods;

    while (kb_poll_key(&scan, &mods)) {
        scan = scancode_to_char(scan, mods);
        if (scan != 0)
            return scan;
    }
    return 0;
}

void kb_restore();

/* kb_install (31e6:03f3) */
void kb_install()
{
    if (cfg_bios_keyboard == 0) {
        g_old_int9 = getvect(9);
        setvect(9, kb_isr);
        g_raw_key_fn = kb_poll_scan;
        atexit(kb_restore);
    }
    g_menu_get_key = kb_poll_ascii;
    return;
}

/* kb_restore (31e6:0451) */
void kb_restore()
{
    if (g_old_int9 != 0) {
        setvect(9, g_old_int9);
        *g_bios_key_head = *g_bios_key_tail;
        g_old_int9 = 0;
    }
    return;
}

/* kb_clear_key_owners (31e6:0498) */
void kb_clear_key_owners()
{
    memset(g_key_owner, 0, sizeof(g_key_owner));
    return;
}

/* kb_assign_key (31e6:04bb) */
void kb_assign_key(scan, player)
int scan, player;
{
    if (scan < 0 || scan >= 128)
        return;
    g_key_owner[scan] = player + 1;
    return;
}

/* kb_finish_key_owners (31e6:04e8): keys nobody uses go to `nobody` */
void kb_finish_key_owners(nobody)
int nobody;
{
    int i;

    for (i = 0; i < 128; i++) {
        if (g_key_owner[i] != 0)
            g_key_owner[i]--;
        else
            g_key_owner[i] = nobody;
    }
    return;
}

/* kb_set_player_keys (31e6:0525) */
void kb_set_player_keys(keys)
int *keys;
{
    g_kb_player_keys = keys;
    return;
}
