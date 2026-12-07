; module15_winlose.inc - Module 15: Phase 5 Reset Support (Noor)
; Procedures: ResetEnemies, ResetLevel (ResetMap, camera reset, entity table reset on new life)

; ResetEnemies : ents = ents_init (entity table reset)
ResetEnemies:
        push cx
        push si
        push di
        push es
        push ds
        pop es
        mov si, ents_init
        mov di, ents
        mov cx, ENT_MAX*ENT_SIZE
        cld
        rep movsb
        pop es
        pop di
        pop si
        pop cx
        ret

; ResetLevel : called on new life to reset map, entity table, and camera
ResetLevel:
        call ResetMap
        call ResetEnemies
        mov word [camera_x], 0
        ret
