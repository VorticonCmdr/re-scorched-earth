/* screenwipe.c -- screen-wipe dispatcher (Ghidra segment 2917).
 *
 *     BCC -c -ml -N -v screenwipe.c    (-N ON: stack-check prologue present)
 *
 * screen_wipe (2917:000b, len 0xb7, myoff 0):
 *   Normalise the two corners so (x1,y1) is the top-left and (x2,y2) the
 *   bottom-right (xor-swap each axis when out of order), then clear the
 *   rectangle with one of seven wipe effects chosen by a dense switch.  The
 *   effect is the constant 1 (wipe_blocks_random); the other six cases are
 *   compiled in but never selected.  Each case calls its wipe routine with
 *   (x1, y1, x2, y2); all seven are forward intra-module calls -> one
 *   far-call-opt byte apiece (9a -> 90 0e e8) in the EXE.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/SCREENWI.OBJ SCREENWI_TEXT 2917:000b 0xb7 0x0
 */

extern void wipe_blocks_ordered();      /* 2917:00ca (case 0) */
extern void wipe_blocks_random();       /* 2917:0201 (case 1, the one used) */
extern void wipe_radial();              /* 2917:026b (case 2) */
extern void wipe_from_centre();         /* 2917:0319 (case 3) */
extern void wipe_blinds();              /* 2917:041d (case 4) */
extern void wipe_columns();             /* 2917:046c (case 5) */
extern void wipe_shrinking_frames();    /* 2917:054a (case 6) */

screen_wipe(x1, y1, x2, y2)
int x1, y1, x2, y2;
{
    if (x1 > x2) {
        x1 ^= x2;
        x2 ^= x1;
        x1 ^= x2;
    }
    if (y1 > y2) {
        y1 ^= y2;
        y2 ^= y1;
        y1 ^= y2;
    }
    switch (1) {
    case 0:
        wipe_blocks_ordered(x1, y1, x2, y2);
        break;
    case 1:
        wipe_blocks_random(x1, y1, x2, y2);
        break;
    case 2:
        wipe_radial(x1, y1, x2, y2);
        break;
    case 3:
        wipe_from_centre(x1, y1, x2, y2);
        break;
    case 4:
        wipe_blinds(x1, y1, x2, y2);
        break;
    case 5:
        wipe_columns(x1, y1, x2, y2);
        break;
    case 6:
        wipe_shrinking_frames(x1, y1, x2, y2);
        break;
    }
}
