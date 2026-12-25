/* mtndraw.c -- mountain_draw: the mountain object's draw method (seg 3c44).
 *
 *     BCC -c -ml -N -v mtndraw.c      (-N on; -v standard)
 *
 * mountain_draw (3c44:0004, len 0x566 == 1382 bytes, myoff 0):
 *   Draws the terrain for a round.  Reads an MTN mountain file into a stack
 *   buffer, then either CROPS or MIRRORS it to fill the requested rectangle,
 *   or -- when no file is set / fails -- generates random land.  Two large,
 *   near-symmetric pixel-draw blocks (crop path and mirror path).
 *
 *   int mountain_draw(obj, x1, y1, x2, y2)   -- all K&R implicit int / far obj
 *       obj  = bp+6   far ptr to the mountain object
 *              (obj+0xa/+0xc = far ptr to the file name, a 32-bit field)
 *       x1   = bp+0xa     y1 = bp+0xc     x2 = bp+0xe     y2 = bp+0x10
 *       (width  = (x2 - y2? ) ... see note; the code computes
 *        [bp-0xa] = bp+0xc - bp+0x10 + 1   and   tmp = bp+0xe - bp+0xa + 1,
 *        i.e. the args pair up as a rectangle; confirm the x/y naming on recon)
 *
 * *** SCAFFOLD ONLY -- NOT A COMPILABLE BODY ***
 * This function is 1382 bytes with file I/O, FP scaling, and two big nested
 * draw loops.  It is too large to draft blindly to byte-exactness; it needs
 * interactive reconstruction with the compile/verify loop, section by section.
 * Below is the confirmed groundwork (globals, the on-stack structs, the local
 * slot map, and the control-flow section map) to build on.  Verify with:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/MTNDRAW.OBJ MTNDRAW_TEXT 3c44:0004 0x566 0x0
 *
 * ---------------------------------------------------------------------------
 * GLOBALS used (all masked DGROUP; write plain extern):
 *   g_is_cavern        0x50d8  int        (1 if SKY is Cavern)
 *   cfg_sky            0x5110  int
 *   g_dirt_red/green/blue  0xdd4c/0xdd4e/0xdd50  int (0-63)
 *   g_explosion_scale  0x50da  double     (used to scale the file dimensions)
 *   g_put_pixel        0xeef4  void(*)(x,y,colour)   lcall [0xeef4]
 *
 * CALLS (targets; masked far calls unless noted):
 *   0:0xa2ce   stack-check (the -N prologue helper)
 *   0:0x45a2   (dx:ax <- ) something from the obj filename ptr   [sprintf? strdup?]
 *   223a:0xb6b / 223a:0x83f / 223a:0xbcb / 223a:0xc20   string/path helpers
 *              on the file-name buffer [bp-0x44]
 *   0:0x476b   _fread(ptr,size,n,stream)  -- called 7x (header + row reads)
 *   0:0x1e97   malloc-ish (arg = count*4)   -> dx:ax (a far buffer -> [bp-0x10/-0x12])
 *   2bf9:0xf7  random_unit (FP)             [the random-land / scatter path]
 *   0:0x14df   __ftol (double->long, compiler cast helper)
 *   32c2:0xa26 ... (two calls, draw/column helper)
 *   456b:5     draw helper (two calls)
 *   0:0x488e / 0:0x4910   fseek / ftell / fopen-family on the FILE [bp-0x34]
 *   32c2:0x1519  draw_sky_pixel (same callback used by mirv/plot_cluster)
 *   0:0x164f , 0:0x40d0   tail helpers (free name / finish)
 *
 * ON-STACK STRUCTS (enter 0x44 == 68-byte frame):
 *   [bp-0x44]  MTN file-name / path buffer (ss, passed by &)       (0x44..0x34)
 *   [bp-0x34]  FILE struct (0x18 bytes) opened via _fread/fopen    (0x34..0x1c)
 *   ... then the scalar locals below.
 *
 * LOCAL SLOT MAP (observed; declare to reproduce -- several are FP/scratch):
 *   [bp-2],[bp-4]   long name-ptr pair (dx:ax from 0x45a2), zeroed when no file
 *   [bp-0xa]        int  width-ish ((bp+0xc)-(bp+0x10)+1)
 *   [bp-0xc],[bp-0xe],[bp-0x10],[bp-0x12]  ints zeroed at entry (counters/ptr)
 *   [bp-0x13],[bp-0x1b]  BYTE locals (signed-char; watch (int) casts)
 *   [bp-0x16],[bp-0x18]  int FP-fild scratch (int->double sources)
 *   [bp-0x1a],[bp-0x1c],[bp-0x22],[bp-0x24],[bp-0x28],[bp-0x2a],[bp-0x2c],[bp-0x2e]
 *                   loop bounds / indices / file header fields
 *   NOTE: use [[block-scope-local-allocation]] -- several of these are loop-only
 *   and must be declared inside their loop blocks to land at these slots, and
 *   the fild scratch must sit where the build has it.
 *
 * CONTROL-FLOW SECTION MAP (offsets):
 *   0x15-0x28   zero [bp-0xc..-0x12]
 *   0x29-0x65   if (!g_is_cavern && obj->name != 0) name = dup(obj->name);
 *               else name = 0;                      (long at [bp-2:-4])
 *   0x66-0x94   if (name == 0) { random_land(...); goto end(0x566); }
 *   0x97-0x162  open+read MTN header (_fread at 0xa6), compute width/height,
 *               malloc row buffer or random_unit path, FP-scale dimensions
 *   0x163-0x213 outer read/scale loop (0x174..0x21e), inner at 0x26b.. (crop)
 *   0x216-0x3e3 CROP draw path: nested loops, put_pixel via [0xeef4],
 *               draw_sky_pixel (32c2:0x1519)
 *   0x3ec-0x3fe branch: crop (0x556) vs mirror (0x53a/0x3ff)
 *   0x3ff-0x545 MIRROR draw path: near-mirror of the crop block
 *   0x54e-0x569 tail: free name (0x164f), finish (0x40d0), retf
 *
 * UNCERTAINTIES: everything above the slot level is a map, not verified code.
 * The arg x/y pairing, the exact loop forms, the signed-char (int) casts, the
 * FP scale expressions, and the crop-vs-mirror branch each need the compile
 * loop.  Recommend reconstructing in the section order above, verifying the
 * running byte count after each.
 */
