/* config.c -- scorch.cfg reader/writer (Ghidra segment 246a).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N config.c      (this module HAS the stack check -> -N on)
 *
 * State globals (DGROUP): g_cfg_name (0xaa0, far char*), g_cfg_file (0xaa4,
 * FILE* far), g_cfg_exists (0xaa8, int).  Functions reconstructed so far:
 * config_open, config_open_file, config_close.
 */

typedef struct _iobuf FILE;

extern char *g_cfg_name;    /* 0xaa0 */
extern FILE *g_cfg_file;    /* 0xaa4 */
extern int   g_cfg_exists;  /* 0xaa8 */

extern void  free(void *p);
extern char *strdup(char *s);
extern FILE *fopen(char *name, char *mode);
extern int   fclose(FILE *f);

extern int file_exists(char *name);   /* 246a:0470 */

/* config_open (246a:000b): remember a copy of the config file name and whether
 * the file exists. */
config_open(name)
char *name;
{
    free(g_cfg_name);
    g_cfg_name = strdup(name);
    return (g_cfg_exists = file_exists(g_cfg_name));
}

/* config_open_file (246a:0055): open the config file in the given mode, but only
 * if a name is set, it is not already open, and the file exists. */
void config_open_file(mode)
char *mode;
{
    if (g_cfg_name == 0 || g_cfg_file != 0)
        return;
    if (g_cfg_exists == 0)
        return;
    g_cfg_file = fopen(g_cfg_name, mode);
}

/* config_close (246a:009f): close the config file if it is open. */
void config_close()
{
    if (g_cfg_file != 0) {
        fclose(g_cfg_file);
        g_cfg_file = 0;
    }
}

/* file_exists (246a:0470): stub for now (real one reconstructed later). */
int file_exists(name)
char *name;
{
    return 0;
}
