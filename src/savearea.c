/* savearea.c -- save a screen rectangle to RAM or a temp file (segment 4ed0).
 *
 *     BCC -c -ml -N -v savearea.c      (-N ON: stack-check prologue present)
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
extern void      heap_track();          /* 0:0x1c2c */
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
extern char  g_save_tag[];              /* 0x3f15 (heap_track info) */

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
        heap_track(0, 0);
        rec->ptr = buf_alloc(size);
        heap_track(4, g_save_tag);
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
