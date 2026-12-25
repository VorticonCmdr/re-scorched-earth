/* config.c -- scorch.cfg handling (Ghidra segment 246a).
 *
 *     BCC -c -ml -N -v config.c        (-N on)
 *
 * Reconstructed so far: config_open, config_open_file, config_close,
 * config_get_value.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:000b 0x4a 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:0055 0x4a 0x4a
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:009f 0x35 0x94
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:00d4 0xd4 0xc9
 */

typedef struct _iobuf FILE;

extern char *g_config_name;     /* 0aa0: far pointer to the stored config name */
extern FILE *g_config_file;     /* 0aa4: open config FILE*, 0 when closed */
extern int g_config_exists;     /* 0aa8: result of file_exists for the config */
extern char g_line[0x80];       /* cc9e: 128-byte line/result buffer */

extern void free();             /* 0:164f */
extern char *string_new_copy(); /* 3f15:000e */
extern FILE *fopen();            /* 0:45a2 */
extern int fclose();            /* 0:40d0 */
extern int file_exists();        /* 246a:0470 (intra-module) */
extern char *strchr();           /* 0:57de */
extern int stricmp();            /* 0:581d */
extern char *fgets();            /* 0:4261 */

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

/* config_get_value (246a:00d4): scan the config file for a KEY=value line and
 * return the value text (into the shared line buffer); empty string if absent. */
char *config_get_value(key)
char *key;
{
    char *eq;
    char *nl;

    g_line[0] = 0;
    if (g_config_file == 0)
        config_open_file("r");
    if (g_config_file == 0)
        return g_line;
    while (fgets(g_line, 0x80, g_config_file) != 0) {
        if ((int)g_line[0] != ';') {
            if ((eq = strchr(g_line, '=')) != 0) {
                *eq = 0;
                if (stricmp(key, g_line) == 0) {
                    nl = strchr(eq + 1, '\n');
                    if (nl != 0)
                        *nl = 0;
                    return eq + 1;
                }
            }
        }
    }
    config_close();
    g_line[0] = 0;
    return g_line;
}
