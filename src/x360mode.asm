; x360mode.asm -- 360x480 256-colour mode (Ghidra segment 4d6e).
;
;     TASM /mx x360mode.asm        (Turbo Assembler 3.1, from Borland C++ 3.1)
;
; This was a separate assembler source, not inline assembly: every procedure
; saves SI and DI even when unused (USES), there is a BP frame only when there
; are arguments, and a forward `jmp` leaves the one-pass assembler's `nop`.

        .MODEL  LARGE, C
        .DATA
        PUBLIC  g_crtc_360x480
g_crtc_360x480 LABEL WORD               ; 6840: 17 index/value pairs
        DW      06b00h, 05901h, 05a02h, 08e03h, 05e04h, 08a05h
        DW      00d06h, 03e07h, 04009h, 0ea10h, 0ac11h, 0df12h
        DW      02d13h, 00014h, 0e715h, 00616h, 0e317h

ROWBYTES EQU    90                      ; 360 / 4 planes
SEQ     EQU     3c4h
CRTC    EQU     3d4h
GFX     EQU     3ceh

        .CODE
        PUBLIC  x360_set_mode, x360_put_pixel, x360_get_pixel, x360_hline
        PUBLIC  x360_vline, x360_get_image, x360_put_image
        PUBLIC  x360_put_image_masked, x360_fill_box

; x360_set_mode (4d6e:000c): BIOS mode 13h, then unchained 360x480
x360_set_mode PROC FAR USES si di
        mov     ax, 12h
        int     10h
        mov     ax, 13h
        int     10h
        mov     dx, SEQ
        mov     ax, 604h                ; chain-4 off
        out     dx, ax
        mov     ax, 100h                ; synchronous reset
        out     dx, ax
        mov     dx, 3c2h
        mov     al, 0e7h                ; 28 MHz clock
        out     dx, al
        mov     dx, SEQ
        mov     ax, 300h                ; restart the sequencer
        out     dx, ax
        mov     dx, CRTC
        mov     al, 11h                 ; unlock CRTC registers 0-7
        out     dx, al
        inc     dx
        in      al, dx
        and     al, 7fh
        out     dx, al
        dec     dx
        cld
        mov     si, OFFSET g_crtc_360x480
        mov     cx, 17
sm1:    lodsw
        out     dx, ax
        loop    sm1
        ret
x360_set_mode ENDP

; x360_put_pixel (4d6e:004a)
x360_put_pixel PROC FAR USES si di, x:WORD, y:WORD, color:WORD
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, ROWBYTES
        mov     cx, y
        mul     cx
        mov     di, x
        shr     di, 1
        shr     di, 1
        add     di, ax
        mov     cl, BYTE PTR x
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        mov     al, 2                   ; map mask
        mov     dx, SEQ
        out     dx, ax
        mov     al, BYTE PTR color
        stosb
        ret
x360_put_pixel ENDP

; x360_get_pixel (4d6e:007d)
x360_get_pixel PROC FAR USES si di, x:WORD, y:WORD
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, ROWBYTES
        mov     cx, y
        mul     cx
        mov     si, x
        shr     si, 1
        shr     si, 1
        add     si, ax
        mov     ah, BYTE PTR x
        and     ah, 3
        mov     al, 4                   ; read map select
        mov     dx, GFX
        out     dx, ax
        lods    BYTE PTR es:[si]
        xor     ah, ah
        ret
x360_get_pixel ENDP

; x360_hline (4d6e:00ac)
x360_hline PROC FAR USES si di, x1:WORD, x2:WORD, y:WORD, color:WORD
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, ROWBYTES
        mov     cx, y
        mul     cx
        mov     di, x1
        mov     bx, x2
        sub     bx, di
        jnc     hl1
        neg     bx
        xchg    bx, di
hl1:    shr     di, 1
        shr     di, 1
        add     di, ax
        mov     cl, BYTE PTR x1
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        mov     cx, bx
        inc     cx
        cld
hl2:    mov     al, 2
        mov     dx, SEQ
        out     dx, ax
        mov     al, BYTE PTR color
        stosb
        dec     di
        shl     ah, 1
        test    ah, 10h
        jz      hl3
        mov     ah, 1
        inc     di
hl3:    loop    hl2
        ret
x360_hline ENDP

; x360_vline (4d6e:00fb)
x360_vline PROC FAR USES si di, x:WORD, y1:WORD, y2:WORD, color:WORD
        mov     ax, 0a000h
        mov     es, ax
        mov     cl, BYTE PTR x
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        mov     al, 2
        mov     dx, SEQ
        out     dx, ax
        mov     ax, ROWBYTES
        mov     cx, y1
        mul     cx
        mov     di, y2
        sub     cx, di
        jnc     vl1
        neg     cx
vl1:    inc     cx
        mov     di, x
        shr     di, 1
        shr     di, 1
        add     di, ax
        mov     al, BYTE PTR color
        cld
vl2:    stosb
        add     di, ROWBYTES-1
        loop    vl2
        ret
x360_vline ENDP

; x360_get_image (4d6e:013e): width, height, then the pixels column by column
x360_get_image PROC FAR USES si di, x1:WORD, y1:WORD, x2:WORD, y2:WORD, bufoff:WORD, bufseg:WORD
        push    ds
        mov     ax, 0a000h
        mov     ds, ax
        mov     ax, bufseg
        mov     es, ax
        mov     ax, bufoff
        mov     di, ax
        mov     ax, ROWBYTES
        mov     cx, y1
        mul     cx
        sub     cx, y2
        jnc     gi1
        neg     cx
gi1:    inc     cx
        mov     bx, cx
        mov     si, x1
        shr     si, 1
        shr     si, 1
        add     si, ax
        mov     cx, x2
        sub     cx, x1
        jnc     gi2
        neg     cx
gi2:    inc     cx
        mov     ax, cx
        stosw
        mov     ax, bx
        stosw
        mov     ah, BYTE PTR x1
        and     ah, 3
        mov     dx, GFX
        mov     al, 4
        cld
gi3:    out     dx, ax
        push    cx
        push    si
        mov     cx, bx
gi4:    movsb
        add     si, ROWBYTES-1
        loop    gi4
        pop     si
        pop     cx
        inc     ah
        test    ah, 4
        jz      gi5
        mov     ah, 0
        inc     si
gi5:    loop    gi3
        pop     ds
        ret
x360_get_image ENDP

; x360_put_image (4d6e:01a9)
x360_put_image PROC FAR USES si di, x:WORD, y:WORD, bufoff:WORD, bufseg:WORD
        push    ds
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, bufseg
        mov     ds, ax
        mov     ax, bufoff
        mov     si, ax
        lodsw
        mov     cx, ax
        lodsw
        mov     bx, ax
        push    cx
        mov     ax, ROWBYTES
        mov     cx, y
        mul     cx
        mov     di, x
        shr     di, 1
        shr     di, 1
        add     di, ax
        mov     cl, BYTE PTR x
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        pop     cx
        mov     dx, SEQ
        mov     al, 2
        cld
pi1:    out     dx, ax
        push    cx
        push    di
        mov     cx, bx
pi2:    movsb
        add     di, ROWBYTES-1
        loop    pi2
        pop     di
        pop     cx
        shl     ah, 1
        test    ah, 10h
        jz      pi3
        mov     ah, 1
        inc     di
pi3:    loop    pi1
        pop     ds
        ret
x360_put_image ENDP

; x360_put_image_masked (4d6e:0205): skips pixels of colour `skip`
x360_put_image_masked PROC FAR USES si di, x:WORD, y:WORD, bufoff:WORD, bufseg:WORD, skip:WORD
        push    ds
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, bufseg
        mov     ds, ax
        mov     ax, bufoff
        mov     si, ax
        lodsw
        mov     cx, ax
        lodsw
        mov     bx, ax
        push    cx
        mov     ax, ROWBYTES
        mov     cx, y
        mul     cx
        mov     di, x
        shr     di, 1
        shr     di, 1
        add     di, ax
        mov     cl, BYTE PTR x
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        pop     cx
        mov     dx, SEQ
        cld
pm1:    mov     al, 2
        out     dx, ax
        push    cx
        push    di
        mov     cx, bx
pm2:    mov     al, BYTE PTR skip
        cmp     [si], al
        jne     pm3
        add     di, ROWBYTES
        inc     si
        loop    pm2
        jmp     pm4
pm3:    movsb
        add     di, ROWBYTES-1
        loop    pm2
pm4:    pop     di
        pop     cx
        shl     ah, 1
        test    ah, 10h
        jz      pm5
        mov     ah, 1
        inc     di
pm5:    loop    pm1
        pop     ds
        ret
x360_put_image_masked ENDP

; x360_fill_box (4d6e:0271)
x360_fill_box PROC FAR USES si di, x1:WORD, y1:WORD, x2:WORD, y2:WORD, color:WORD
        push    ds
        mov     ax, 0a000h
        mov     es, ax
        mov     ax, ROWBYTES
        mov     cx, y1
        mul     cx
        sub     cx, y2
        jnc     fb1
        neg     cx
fb1:    inc     cx
        mov     bx, cx
        mov     di, x1
        shr     di, 1
        shr     di, 1
        add     di, ax
        mov     cl, BYTE PTR x1
        and     cl, 3
        mov     ah, 1
        shl     ah, cl
        mov     cx, x2
        sub     cx, x1
        jnc     fb2
        neg     cx
fb2:    inc     cx
        mov     dx, SEQ
        mov     al, 2
        cld
fb3:    out     dx, ax
        push    cx
        push    di
        push    ax
        mov     cx, bx
fb4:    mov     al, BYTE PTR color
        stosb
        add     di, ROWBYTES-1
        loop    fb4
        pop     ax
        pop     di
        pop     cx
        shl     ah, 1
        test    ah, 10h
        jz      fb5
        mov     ah, 1
        inc     di
fb5:    loop    fb3
        pop     ds
        ret
x360_fill_box ENDP
        END
