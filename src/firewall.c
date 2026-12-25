/* firewall.c -- anti-tamper check counter (Ghidra segment 2d0b).
 *
 *     BCC -c -ml -N -v firewall.c      (-N on)
 *
 * firewall_count (2d0b:0009, len 0x3a, myoff 0):
 *   Bumps a failed-check counter; while the flag is still armed, looks up the
 *   FIREWALL_FATAL environment variable -- if it is set the program aborts,
 *   otherwise the flag is disarmed.
 */

extern int   g_firewall_fail_count;     /* 0x1d7a */
extern int   g_firewall_flag;           /* 0x1d74 */
extern char  g_firewall_var[];          /* 0x1d7c ("FIREWALL_FATAL") */

extern char *getenv();                  /* 0:4c6f */
extern void  abort();                   /* 0:1563 */

firewall_count()
{
    g_firewall_fail_count++;
    if (g_firewall_flag) {
        if (getenv(g_firewall_var) == 0)
            g_firewall_flag = 0;
        else
            abort();
    }
    return;
}

#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>

struct category {
    struct category *next;
    char *name;
};

extern int   g_debug_all;               /* 0x1d70: DEBUG_OPT is "*" */
extern int   g_debug_log_open;          /* 0x1d72 */
extern FILE *g_debug_file;              /* 0x1d76 */
extern struct category *g_debug_categories[];   /* 0xcd4a: by first letter */

extern void  debug_printf(char *fmt, ...);      /* 0x3e60:000d */
extern int   stricmp();                 /* 0:581d */
extern char *strdup();                  /* 0:5876 */
extern char *strtok();                  /* 0:59d9 */
extern void *malloc();                  /* 0:3340 */
extern int   unlink();                  /* 0:2212 */
void debug_open_log();

/* debug_reopen_log (2d0b:0043) */
void debug_reopen_log()
{
    if (g_debug_log_open != 0)
        debug_open_log();
}

/* firewall_summary (2d0b:005f): at exit. */
void firewall_summary()
{
    if (g_debug_file != 0)
        fclose(g_debug_file);
    if (g_firewall_fail_count != 0) {
        fprintf(stderr, "****************************************\n");
        fprintf(stderr, "** %d firewall%s triggered!\n", g_firewall_fail_count,
                g_firewall_fail_count == 1 ? " was" : "s were");
        fprintf(stderr, "****************************************\n");
    }
    return;
}

/* assert_failed (2d0b:00da) */
void assert_failed(char *file, long line)
{
    debug_printf("### FIREWALL: Exception caught at \"%s\", line %ld.\n", file, line);
    firewall_count();
    return;
}

/* assert_failed_msg (2d0b:0108) */
void assert_failed_msg(char *file, long line, char *msg)
{
    debug_printf("### FIREWALL: Exception caught at \"%s\", line %ld.\n", file, line);
    debug_printf("          %s\n", msg);
    firewall_count();
    return;
}

/* debug_category_on (2d0b:0148): is the category listed in DEBUG_OPT? */
int debug_category_on(char *name)
{
    struct category *c;

    if (g_debug_log_open == 0)
        debug_open_log();
    if (g_debug_all != 0 || name == 0)
        return 1;
    if (!isalpha(*name)) {
        debug_printf("Bad category %s: must start with alphabetic char\n", name);
        return 0;
    }
    for (c = g_debug_categories[isupper(*name) ? tolower(*name) : *name]; c != 0; c = c->next)
        if (stricmp(c->name, name) == 0)
            return 1;
    return 0;
}

/* debug_print_category (2d0b:0211): no caller found.  Original bug: the text is
 * formatted into buf, but the format itself is printed. */
void debug_print_category(char *name, char *fmt, ...)
{
    va_list ap;
    char buf[2048];

    if (g_debug_log_open == 0)
        debug_open_log();
    if (debug_category_on(name) == 0)
        return;
    va_start(ap, fmt);
    debug_printf("### DEBUG INFO: ");
    vsprintf(buf, fmt, ap);
    debug_printf("%s\n", fmt);
    return;
}

/* debug_parse_categories (2d0b:0284): split DEBUG_OPT into lists. */
void debug_parse_categories(char *s)
{
    struct category *c;
    char *tok;

    s = strdup(s);
    if (s == 0)
        debug_printf("Unable to allocate memory.\n");
    for (tok = strtok(s, " \t:"); tok != 0; tok = strtok(0L, " \t:")) {
        if (!isalpha(*tok)) {
            debug_printf("Bad category %s: must start with alphabetic char\n", tok);
            return;
        }
        c = malloc(8);
        if (c == 0)
            debug_printf("Unable to allocate memory.");
        c->name = tok;
        c->next = g_debug_categories[isupper(*tok) ? tolower(*tok) : *tok];
        g_debug_categories[isupper(*tok) ? tolower(*tok) : *tok] = c;
    }
    return;
}

/* debug_open_log (2d0b:03c2): recreate scorch.dbg, read DEBUG_OPT. */
void debug_open_log()
{
    char *opt;

    g_debug_log_open = 1;
    unlink("scorch.dbg");
    g_debug_file = fopen("scorch.dbg", "wt");
    opt = getenv("DEBUG_OPT");
    if (opt == 0)
        return;
    if (stricmp(opt, "*") == 0)
        g_debug_all = 1;
    else
        debug_parse_categories(opt);
    return;
}
