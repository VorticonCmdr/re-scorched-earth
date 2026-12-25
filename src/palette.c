/* palette.c -- VGA DAC palette read/rotate/write via direct port I/O
 * (Ghidra segment 4d9b).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v palette.c          (this module has NO stack check -> -N off;
 *                                    inline asm -- may need -B if BCC balks)
 *
 * Functions reconstructed so far: palette_read.
 *
 * NOTE (uncertain): the destination buffer is loaded as es:di = 4f38:6862,
 * i.e. a FAR object at offset 0x6862 in segment 0x4f38 (NOT DGROUP ~0x5f38).
 * Drafted below as `seg g_palette_buf` / `offset g_palette_buf` so both halves
 * become relocations (which cmpfn masks).  The parent must confirm from the OBJ
 * fixups whether 0x4f38 and 0x6862 are a SEG+OFFSET fixup pair on one far
 * global; if either is really a literal, drop the operator and use the constant.
 */

extern char far g_palette_buf[];   /* 4f38:6862: 256*3 DAC bytes */

/* palette_read (4d9b:0006): wait for vertical retrace, then read `count` DAC
 * colour registers starting at `start` into the buffer (3 bytes each). */
palette_read(start, count)
int start;
int count;
{
    asm mov dx, 0x3da
pr_wait1:
    asm in al, dx
    asm and al, 8
    asm jne pr_wait1
pr_wait2:
    asm in al, dx
    asm and al, 8
    asm je pr_wait2
    asm mov dx, 0x3c7
    asm mov al, byte ptr start
    asm out dx, al
    asm mov di, seg g_palette_buf
    asm mov es, di
    asm mov di, offset g_palette_buf
    asm mov dx, 0x3c9
    asm sub ch, ch
    asm mov cl, byte ptr count
pr_loop:
    asm in al, dx
    asm stosb
    asm in al, dx
    asm stosb
    asm in al, dx
    asm stosb
    asm loop pr_loop
}
