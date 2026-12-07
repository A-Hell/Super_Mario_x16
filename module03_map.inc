; module03_map.inc - Module 3: ResetMap (Phase 5 Reset Support - Noor)
; Procedure: ResetMap

; ResetMap : level_work = level_orig (one block move)
ResetMap:
        push cx
        push si
        push di
        push es
        push ds
        pop es
        mov si, level_orig
        mov di, level_work
        mov cx, MAP_SIZE
        cld
        rep movsb
        pop es
        pop di
        pop si
        pop cx
        ret
