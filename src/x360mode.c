/* x360mode.c -- enable the custom 360x480 256-colour mode (Ghidra seg 4d6e).
 *
 *     BCC -c -ml -v x360mode.c         (-N off)   [inline asm; may need -B]
 *
 * x360_set_mode (4d6e:000c): BIOS mode 12h then 13h, then reprogram the
 * Sequencer/CRTC for 360x480x256.  Pure inline assembler.
 */

extern unsigned g_crtc_360x480[];   /* 0x6840: 17 word register pairs */

x360_set_mode()
{
    asm {
        mov     ax,0x12
        int     0x10
        mov     ax,0x13
        int     0x10
        mov     dx,0x3c4
        mov     ax,0x604
        out     dx,ax
        mov     ax,0x100
        out     dx,ax
        mov     dx,0x3c2
        mov     al,0xe7
        out     dx,al
        mov     dx,0x3c4
        mov     ax,0x300
        out     dx,ax
        mov     dx,0x3d4
        mov     al,0x11
        out     dx,al
        inc     dx
        in      al,dx
        and     al,0x7f
        out     dx,al
        dec     dx
        cld
        mov     si,offset g_crtc_360x480
        mov     cx,0x11
    }
x360_loop:
    asm {
        lodsw
        out     dx,ax
        loop    x360_loop
    }
}
