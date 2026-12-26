/* config.cpp -- scorch.cfg handling (Ghidra segment 246a).
 *
 *     BCC -c -ml -N -v -vi config.cpp        (-N on)
 *
 * Reconstructed COMPLETE in segment order (obj offset = EXE addr - 0xb):
 * config_open, config_open_file, config_close, config_get_value,
 * config_set_value, config_set_valuef, file_exists, config_create, config_free.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:000b 0x4a 0x0
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:0055 0x4a 0x4a
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:009f 0x35 0x94
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:00d4 0xd4 0xc9
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:01a8 0x287 0x19d
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:042f 0x41 0x424
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:0470 0x2d 0x465
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:049d 0x117 0x492
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CONFIG.OBJ CONFIG_TEXT 246a:05b4 0x2a 0x5a9
 */

#include <stdarg.h>

typedef struct _iobuf FILE;


char *g_config_name = 0;                /* 0aa0: far pointer to the stored config name */
FILE *g_config_file = 0;                /* 0aa4: open config FILE*, 0 when closed */
int g_config_exists = 0;                /* 0aa8: result of file_exists for the config */
char g_line[0x80];                      /* cc9e: 128-byte line/result buffer */

extern "C" char *string_new_copy(...); /* 3f15:000e */
extern "C" FILE *fopen(...);            /* 0:45a2 */
extern "C" int fclose(...);            /* 0:40d0 */
extern "C" int file_exists(...);        /* 246a:0470 (intra-module) */
extern "C" char *strchr(...);           /* 0:57de */
extern "C" char *strrchr(...);          /* 0:598c */
extern "C" char *strcpy(...);           /* 0:584d */
extern "C" char *strcat(...);           /* 0:579f */
extern "C" int strcmp(...);            /* 0:581d */
extern "C" char *fgets(...);            /* 0:4261 */
extern "C" int fputs(...);              /* 0:45fb */
extern "C" int fseek(...);              /* 0:488e */
extern "C" int access(...);             /* 0:3f2f */
extern "C" int unlink(...);             /* 0:2212 */
extern "C" int rename(...);             /* 0:55cf */
extern "C" int sprintf(...);            /* 0:5754 */
extern "C" int vsprintf(...);           /* 0:577a */
extern "C" void pointer_show(...);      /* 54e7:0147 */
extern "C" void show_error_message(...); /* 400b:033a (printf-style box) */

extern char *g_msg_cannot_rename;   /* 23d0: "cannot rename" message */
extern char *g_msg_cannot_open;   /* 239c: "cannot create" message */

/* config_open (246a:000b): remember the config file name and whether it exists. */
config_open(name)
char *name;
{
    delete[] g_config_name;
    g_config_name = string_new_copy(name);
    return (g_config_exists = file_exists(g_config_name));
}

/* config_open_file (246a:0055): open the config file in the given mode, but only
 * if a name is set, it is not already open, and the file exists. */
void config_open_file(char *mode)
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
char *config_get_value(char *key)
{
    char *eq;
    char *nl;

    g_line[0] = 0;
    if (g_config_file == 0)
        config_open_file("rt");
    if (g_config_file == 0)
        return g_line;
    while (fgets(g_line, 0x80, g_config_file) != 0) {
        if ((int)g_line[0] != ';') {
            if ((eq = strchr(g_line, '=')) != 0) {
                *eq = 0;
                if (strcmp(key, g_line) == 0) {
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

/* config_set_value (246a:01a8): rewrite the KEY=value line for the key named in
 * `line` ("KEY=value"), copying the file through a .bak.  No real caller, and it
 * carries a bug: the matched line is rewritten with only the key (the value is
 * dropped). */
int config_set_value(char *line)
{
    FILE *fp;
    FILE *fout;
    char *eq;
    char *p;
    char buf[128];

    eq = strchr(line, '=');
    if (eq == 0)
        return -1;
    *eq = 0;
    p = config_get_value(line);
    config_close();
    if (*p == 0) {
        if (g_config_name == 0)
            return -1;
        fp = fopen(g_config_name, "at+");
        if (fp == 0)
            return -1;
        fseek(fp, 0L, 2);
        *eq = '=';
        fputs(line, fp);
        fputs("\n", fp);
        fclose(fp);
        return 0;
    }
    if (strcmp(p, eq + 1) == 0)
        return 0;
    strcpy(buf, g_config_name);
    p = strrchr(buf, '.');
    if (p == 0)
        strcat(buf, ".bak");
    else
        strcpy(p, ".bak");
    unlink(buf);
    if (rename(g_config_name, buf) == -1)
        return -1;
    if ((fp = fopen(buf, "rt")) == 0)
        return -1;
    if ((fout = fopen(g_config_name, "wt")) == 0) {
        fclose(fp);
        return -1;
    }
    while (fgets(buf, 0x80, fp) != 0) {
        if ((int)buf[0] != ';') {
            if ((p = strchr(buf, '=')) != 0) {
                *p = 0;
                if (strcmp(line, buf) == 0)
                    sprintf(buf, "%s\n", line);   /* bug: value dropped */
                else
                    *p = '=';
            }
        }
        fputs(buf, fout);
    }
    fclose(fp);
    fclose(fout);
    return 0;
}

/* config_set_valuef (246a:042f): printf-style front end for config_set_value. */
int config_set_valuef(char *fmt, ...)
{
    va_list ap;
    char buf[80];

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    return config_set_value(buf);
}

/* file_exists (246a:0470): true when access() reports the file is present. */
int file_exists(char *name)
{
    return access(name, 0) == 0;
}

/* config_create (246a:049d): rename any existing config to .bak and open a fresh
 * one for writing; pop an error box (and return 0) if the rename or open fails. */
FILE *config_create()
{
    char *dot;
    FILE *f;

    config_close();
    if (file_exists(g_config_name)) {
        strcpy(g_line, g_config_name);
        dot = strrchr(g_line, '.');
        if (dot == 0)
            strcat(g_line, ".bak");
        else
            strcpy(dot, ".bak");
        unlink(g_line);
        if (rename(g_config_name, g_line) == -1) {
            pointer_show();
            show_error_message(g_msg_cannot_rename, g_config_name, g_line);
            return 0;
        }
    }
    f = fopen(g_config_name, "w+t");
    if (f == 0) {
        pointer_show();
        show_error_message(g_msg_cannot_open, g_config_name);
    } else {
        g_config_exists = 1;
    }
    return f;
}

/* config_free (246a:05b4): close the file and release the stored name. */
void config_free()
{
    config_close();
    delete[] g_config_name;
    g_config_name = 0;
    g_config_exists = 0;
}
