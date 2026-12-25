; gfxpos.asm -- graphics position (3667:07c1 = EXE 26e3:0001)
;
;     TASM /mx gfxpos.asm
;
; Assembler source is an assumption: there is no stack check and no jump
; before the epilogue, unlike every C function around it.

        .MODEL  LARGE, C
        .DATA
        EXTRN   g_gfx_x:WORD, g_gfx_y:WORD      ; 99fe, 9a00

        .CODE
        PUBLIC  gfx_set_position

gfx_set_position PROC FAR x:WORD, y:WORD
        mov     ax, x
        mov     g_gfx_x, ax
        mov     ax, y
        mov     g_gfx_y, ax
        xor     ax, ax
        ret
gfx_set_position ENDP
        END
