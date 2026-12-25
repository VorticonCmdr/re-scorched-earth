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
