/* menuerr.c -- fatal-error reporter for the menu system (Ghidra segment 4f19).
 *
 *     BCC -c -ml -v menuerr.c          (-N OFF: no stack-check prologue)
 *
 * menu_fatal_error (4f19:000c, len 0x40, myoff 0, segment-leading):
 *   printf-style: format the message into the shared menu text buffer, drop
 *   back to text mode, print it and exit(1).  Uses <stdarg.h> varargs, so the
 *   definition must be ANSI-prototyped (K&R cannot express `...`).
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MENUERR.OBJ MENUERR_TEXT 4f19:000c 0x40 0x0
 */

#include <stdarg.h>

extern int  vsprintf();             /* 0:577a */
extern void exit_graphics();        /* 4ea1:0198 -- back to text mode 3 */
extern int  cputs();                /* 0:549f -- print the message in text mode */
extern void exit();                 /* 0:175b */

extern char g_menu_text_buffer[];   /* 0xf05a */

menu_fatal_error(char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(g_menu_text_buffer, fmt, ap);
    exit_graphics();
    cputs(g_menu_text_buffer);
    exit(1);
}
