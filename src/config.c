/* config.c -- scorch.cfg handling (Ghidra segment 246a).
 *
 *     BCC -c -ml -N -v config.c        (-N on)
 *
 * Reconstructed so far: config_open, config_open_file, config_close.
 */

typedef struct _iobuf FILE;

extern char *g_config_name;     /* 0aa0: far pointer to the stored config name */
extern FILE *g_config_file;     /* 0aa4: open config FILE*, 0 when closed */
extern int g_config_exists;     /* 0aa8: result of file_exists for the config */

extern void free();             /* 0:164f */
extern char *string_new_copy(); /* 3f15:000e */
extern FILE *fopen();           /* 0:45a2 */
extern int fclose();            /* 0:40d0 */
extern int file_exists();       /* 246a:0470 (intra-module) */

/* config_open (246a:000b): remember the config file name and whether it exists. */
config_open(name)
char *name;
{
    free(g_config_name);
    g_config_name = string_new_copy(name);
    return (g_config_exists = file_exists(g_config_name));
}

/* config_open_file (246a:0055): open the config file in the given mode, but only
 * if a name is set, it is not already open, and the file exists. */
void config_open_file(mode)
char *mode;
{
    if (g_config_name == 0 || g_config_file != 0)
        return;
    if (g_config_exists == 0)
        return;
    g_config_file = fopen(g_config_name, mode);
}

/* config_close (246a:009f): close the config file if it is open. */
void config_close()
{
    if (g_config_file != 0) {
        fclose(g_config_file);
        g_config_file = 0;
    }
}
