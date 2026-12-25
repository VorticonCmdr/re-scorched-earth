/* config.c -- scorch.cfg handling (Ghidra segment 246a).
 *
 *     BCC -c -ml -N -v config.c        (-N on)
 *
 * Reconstructed so far: config_open (the segment-leading function).
 */

extern char *g_config_name;     /* 0aa0: far pointer to the stored config name */
extern int g_config_exists;     /* 0aa8: result of file_exists for the config */

extern void free();             /* 0:164f */
extern char *string_new_copy(); /* 3f15:000e */
extern int file_exists();       /* 246a:0470 (intra-module) */

/* config_open (246a:000b): remember the config file name and whether it exists. */
config_open(name)
char *name;
{
    free(g_config_name);
    g_config_name = string_new_copy(name);
    g_config_exists = file_exists(g_config_name);
}
