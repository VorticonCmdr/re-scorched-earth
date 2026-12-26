; palette.asm -- VGA palette through the DAC ports (Ghidra segment 4d9b).
;
;     TASM /mx palette.asm         (Turbo Assembler 3.1, see x360mode.asm)

        .MODEL  LARGE, C
        .DATA
        PUBLIC  g_palette_buffer
g_palette_buffer DB     768 DUP (0)     ; 6862: 256 * 3 bytes

        .CODE
        PUBLIC  palette_read, palette_rotate, palette_buffer_set, palette_write

; wait for the start of the next vertical retrace
RETRACE MACRO
        LOCAL   w1, w2
        mov     dx, 3dah
w1:     in      al, dx
        and     al, 8
        jnz     w1
w2:     in      al, dx
        and     al, 8
        jz      w2
        ENDM

; palette_read (4d9b:0006): `count` colours from `start` into the buffer
palette_read PROC FAR USES si di, start:WORD, count:WORD
        RETRACE
        mov     dx, 3c7h
        mov     al, BYTE PTR start
        out     dx, al
        mov     di, SEG g_palette_buffer
        mov     es, di
        mov     di, OFFSET g_palette_buffer
        mov     dx, 3c9h
        sub     ch, ch
        mov     cl, BYTE PTR count
pr1:    in      al, dx
        stosb
        in      al, dx
        stosb
        in      al, dx
        stosb
        loop    pr1
        ret
palette_read ENDP

; palette_rotate (4d9b:003b): move the buffer down one colour, then write it
palette_rotate PROC FAR USES si di, start:WORD, count:WORD
        sub     ah, ah
        mov     al, BYTE PTR count
        sub     cx, cx
        add     cx, ax
        add     cx, ax
        add     cx, ax
        push    WORD PTR g_palette_buffer
        push    WORD PTR g_palette_buffer+2
        mov     si, OFFSET g_palette_buffer+3
        mov     di, OFFSET g_palette_buffer
        mov     ax, ds
        mov     es, ax
        sub     cx, 3
        shr     cx, 1
        rep     movsw
        mov     al, BYTE PTR count
        and     al, 1
        cmp     al, 1
        je      ro1
        mov     ax, es:[si]
        mov     es:[di], ax
        inc     si
        inc     di
ro1:    pop     bx
        pop     ax
        stosw
        mov     es:[di], bl
        RETRACE
        mov     dx, 3c8h
        mov     al, BYTE PTR start
        out     dx, al
        mov     si, OFFSET g_palette_buffer
        mov     dx, 3c9h
        sub     ch, ch
        mov     cl, BYTE PTR count
ro2:    lodsb
        out     dx, al
        lodsb
        out     dx, al
        lodsb
        out     dx, al
        loop    ro2
        ret
palette_rotate ENDP

; palette_buffer_set (4d9b:00a8): one colour of the buffer
palette_buffer_set PROC FAR USES si di, index:WORD, red:WORD, green:WORD, blue:WORD
        mov     di, OFFSET g_palette_buffer
        mov     ax, ds
        mov     es, ax
        sub     ah, ah
        mov     al, BYTE PTR index
        sub     cx, cx
        add     cx, ax
        add     cx, ax
        add     cx, ax
        add     di, cx
        mov     al, BYTE PTR red
        mov     es:[di], al
        inc     di
        mov     al, BYTE PTR green
        mov     es:[di], al
        inc     di
        mov     al, BYTE PTR blue
        mov     es:[di], al
        ret
palette_buffer_set ENDP

; palette_write (4d9b:00db): `count` colours from the buffer to the DAC
palette_write PROC FAR USES si di, start:WORD, count:WORD
        RETRACE
        mov     dx, 3c8h
        mov     al, BYTE PTR start
        out     dx, al
        mov     si, OFFSET g_palette_buffer
        mov     dx, 3c9h
        sub     ch, ch
        mov     cl, BYTE PTR count
pw1:    lodsb
        out     dx, al
        lodsb
        out     dx, al
        lodsb
        out     dx, al
        loop    pw1
        ret
palette_write ENDP
        END
