/* dbgprintf.c -- developer debug output (Ghidra segment 4e60).
 *
 *     BCC -c -ml -v dbgprintf.c        (-N OFF: no stack-check prologue, plain
 *                                    `enter 4,0`)
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/DBGPRINT.OBJ DBGPRINT_TEXT 4e60:000d 0xa9 0x0
 *
 * debug_printf (4e60:000d, len 0xa9, myoff 0):
 *   printf-style developer trace.  g_debug_output: 0 = off (do nothing), 1 =
 *   monochrome screen, 2 = append to scorch.dbg.  On the first call it either
 *   opens the file (mode 2; bails if fopen fails) or clears the mono screen.
 *   Each call formats into a shared buffer with vsprintf, then writes it to the
 *   file (fprintf + fflush) or the mono screen (mono_puts).
 *
 * First varargs fn in this module; va_list is the 4-byte `enter 4,0` local.
 * mono_clear (4e60:0181) and mono_puts (4e60:00b6) are forward intra-module
 * calls -> 2 expected far-call-opt bytes (9a->90).  fopen/vsprintf/fprintf/
 * fflush are masked far library calls.  DGROUP strings (masked offsets):
 * 0x6e68 "scorch.dbg", 0x6e73 "wt", 0x6e76 "%s".
 */

#include <stdio.h>
#include <stdarg.h>

extern int   g_debug_output;          /* 0x6e64 : 0 off / 1 mono / 2 file */
extern int   g_debug_first;         /* 0x6e66 : 1 until the first call runs */
extern char  g_dbg_filename[];      /* 0x6e68 : "scorch.dbg" */
extern char  g_dbg_filemode[];      /* 0x6e73 : "wt" */
extern char  g_dbg_fmt_s[];         /* 0x6e76 : "%s" */
extern FILE far *g_debug_fp;        /* 0xef48 : open trace file */
extern char  g_dbg_buffer[];        /* 0xef54 : formatted-line scratch */

extern void mono_clear();           /* 4e60:0181 (forward, far-call-opt) */
extern void mono_puts();            /* 4e60:00b6 (forward, far-call-opt) */

void debug_printf(char *fmt, ...)
{
    va_list ap;

    if (g_debug_output == 0)
        return;
    if (g_debug_first == 1) {
        g_debug_first = 0;
        if (g_debug_output == 2) {
            g_debug_fp = fopen(g_dbg_filename, g_dbg_filemode);
            if (g_debug_fp == 0)
                return;
        } else {
            mono_clear();
        }
    }
    va_start(ap, fmt);
    vsprintf(g_dbg_buffer, fmt, ap);
    if (g_debug_output == 2) {
        fprintf(g_debug_fp, g_dbg_fmt_s, g_dbg_buffer);
        fflush(g_debug_fp);
    } else {
        mono_puts(g_dbg_buffer);
    }
    return;
}

extern char far *g_mono_screen;     /* 0xef4c : b000:0000 */
extern int  g_mono_row;             /* 0xef50 */
extern int  g_mono_col;             /* 0xef52 */
extern char g_mono_attr;            /* 0x6e62 */
void mono_scroll();

/* mono_puts (4e60:00b6): text to the monochrome screen. */
void mono_puts(char far *s)
{
    while (*s != 0) {
        switch (*s) {
        case '\n':
        case '\r':
            g_mono_col = 0;
            g_mono_row++;
            mono_scroll();
            break;
        default:
            *(g_mono_screen + g_mono_row * 160 + g_mono_col * 2) = *s;
            g_mono_col++;
            break;
        }
        s++;
    }
}

/* mono_scroll (4e60:0114): scroll by one line once the cursor is past row 24. */
void mono_scroll()
{
    int x, y;

    if (g_mono_row > 24) {
        for (y = 0; y < 24; y++)
            for (x = 0; x <= 79; x++)
                *(int far *)(g_mono_screen + y * 160 + x * 2) =
                    *(int far *)(g_mono_screen + (y + 1) * 160 + x * 2);
        for (x = 0; x <= 79; x++)
            *(g_mono_screen + x * 2 + 24 * 160) = ' ';
        g_mono_row = 24;
    }
}

/* mono_clear (4e60:0181) */
void mono_clear()
{
    int x, y;

    g_mono_screen = (char far *)0xb0000000L;
    for (x = 0; x <= 79; x++)
        for (y = 0; y <= 24; y++) {
            *(g_mono_screen + y * 160 + x * 2) = ' ';
            *(g_mono_screen + y * 160 + x * 2 + 1) = g_mono_attr;
        }
    g_mono_col = 0;
    g_mono_row = 0;
}
