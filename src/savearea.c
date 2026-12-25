/* savearea.c -- save a screen rectangle to RAM or a temp file (segment 4ed0).
 *
 *     BCC -c -ml -v savearea.c         (-N off: no stack check)
 *
 * save_screen_area (4ed0:000d, len 0x1e7, myoff 0):
 *   Allocate a 14-byte record describing the rect (x1,y1,w,h); if w*h+4 fits in
 *   an unsigned it keeps the image in a RAM buffer (kind 2), otherwise it
 *   streams each scanline to a temp file (kind 1).  Returns the record.
 *   Heavy far-pointer / masked-library-call module; all call targets, DGROUP
 *   offsets and the driver vector slot are masked.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SAVEAREA.OBJ SAVEAREA_TEXT 4ed0:000d 0x1e7 0x0
 */

struct savearea {
    int        x1;          /* +0x00 */
    int        y1;          /* +0x02 */
    int        w;           /* +0x04 */
    int        h;           /* +0x06 */
    int        kind;        /* +0x08 : 2 = RAM, 1 = file */
    char far  *ptr;         /* +0x0a : RAM buffer, or the temp-file name */
};

extern void far *mem_alloc();           /* 0:0x1c5a (the 14-byte record) */
extern void far *buf_alloc();           /* 0:0x1e97 (image / row / name) */
extern void      set_new_handler();     /* 0:0x1c2c */
extern void      out_of_memory();       /* 4ed0:0454 (same module) */
extern void far *build_temp_name();     /* 0:0x5b2f (fills the name buffer) */
extern void far *file_open();           /* 0:0x45a2 (name, mode) */
extern void      file_write();          /* 0:0x49f1 (buf,1,n,fp) */
extern void      file_free();           /* 0:0x164f (free row buffer) */
extern void      file_close();          /* 0:0x40d0 (fp) */
extern void      leave_graphics();      /* 0x3ea1:0x198 */
extern void      exit();                /* 0:0x175b */

extern int (far *g_read_rect)();        /* 0xef18 driver: read rect into buffer */
extern int   g_gfx_active;              /* 0x6ee0 */
extern char  g_file_mode[];             /* 0x6ee2 ("wb") */

struct savearea far *
save_screen_area(x1, y1, x2, y2)
register int x1;
int y1, x2, y2;
{
    struct savearea far *rec;
    long total;
    unsigned size;
    char far *fp;
    char far *row;
    char far *name;
    register int y;

    rec = mem_alloc(14);
    rec->x1 = x1;
    rec->y1 = y1;
    rec->w = x2 - x1 + 1;
    rec->h = y2 - y1 + 1;
    total = (long)rec->w * rec->h + 4;
    size = total;
    if (size == total) {
        rec->kind = 2;
        set_new_handler(0L);
        rec->ptr = buf_alloc(size);
        set_new_handler(out_of_memory);
    } else {
        rec->ptr = 0;
    }
    if (rec->ptr == 0) {
        if (g_gfx_active == 0) {
            leave_graphics();
            exit(1);
        }
        name = buf_alloc(15);
        row = buf_alloc(rec->w + 4);
        build_temp_name(name);
        rec->kind = 1;
        rec->ptr = name;
        fp = file_open(name, g_file_mode);
        if (fp == 0) {
            leave_graphics();
            exit(1);
        }
        for (y = y1; y <= y2; y++) {
            (*g_read_rect)(x1, y, x2, y, row);
            file_write(row, 1, rec->w + 4, fp);
        }
        file_free(row);
        file_close(fp);
    } else {
        (*g_read_rect)(x1, y1, x2, y2, rec->ptr);
    }
    return rec;
}

extern void      file_read();           /* 0:0x476b fread (buf,size,n,fp) */
extern void      unlink();              /* 0:0x2212 */
extern void      mem_free();            /* 0:0x1639 (the record) */
extern void      abort();               /* 0:0x1563 */
extern int (far *g_restore_rect)();     /* 0xef1c driver: draw a saved rect */
extern int (far *g_get_pixel)();        /* 0xeef8 */
extern int (far *g_put_pixel)();        /* 0xeef4 */
extern char  g_file_mode_read[];        /* 0x6ee5 ("rb") */

/* restore_screen_area (4ed0:01f4): draw the saved rectangle and free it. */
void restore_screen_area(area)
struct savearea far *area;
{
    struct savearea far *rec;
    int last;
    char far *row;
    char far *fp;
    register int y;

    if (area == 0)
        return;
    rec = area;
    if (rec->kind == 2) {
        (*g_restore_rect)(rec->x1, rec->y1, rec->ptr);
    } else {
        last = rec->y1 + rec->h - 1;
        fp = file_open(rec->ptr, g_file_mode_read);
        if (fp == 0) {
            leave_graphics();
            exit(1);
        }
        row = buf_alloc(rec->w + 4);
        for (y = rec->y1; y <= last; y++) {
            file_read(row, rec->w + 4, 1, fp);
            (*g_restore_rect)(rec->x1, y, row);
        }
        file_close(fp);
        unlink(rec->ptr);
        file_free(row);
    }
    file_free(rec->ptr);
    mem_free(rec);
    return;
}

/* slow_save_rect (4ed0:0330): driver fallback, one g_get_pixel per pixel. */
void slow_save_rect(x1, y1, x2, y2, buf)
int x1, y1, x2, y2;
int far *buf;
{
    char far *p;
    register int x, y;

    *buf = x2 - x1;
    buf++;
    *buf = y2 - y1;
    buf++;
    p = (char far *)buf;
    for (x = x1; x <= x2; x++) {
        for (y = y1; y <= y2; y++) {
            *p = (*g_get_pixel)(x, y);
            p++;
        }
    }
}

/* slow_restore_rect (4ed0:038e): driver fallback for g_restore_rect. */
void slow_restore_rect(x1, y1, buf)
int x1, y1;
int far *buf;
{
    unsigned char far *p;
    int x2, y2;
    register int x, y;

    x2 = *buf + x1;
    buf++;
    y2 = *buf + y1;
    buf++;
    p = (unsigned char far *)buf;
    for (x = x1; x <= x2; x++)
        for (y = y1; y <= y2; y++)
            (*g_put_pixel)(x, y, *p++);
}

/* discard_screen_area (4ed0:03ef): free a saved rectangle without drawing. */
void discard_screen_area(area)
struct savearea far *area;
{
    struct savearea far *rec;

    rec = area;
    if (rec != 0) {
        if (rec->ptr != 0) {
            if (rec->kind == 1)
                unlink(rec->ptr);
            file_free(rec->ptr);
        }
        file_free(rec);
    }
}

/* out_of_memory (4ed0:0454): the new handler. */
void out_of_memory()
{
    abort();
}
