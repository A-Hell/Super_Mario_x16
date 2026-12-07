; data.inc - data for Phase 5 Reset Support (Noor)

camera_x:   dw 0

; ---- enemies: type, state 0, world x, feet y, direction (0 = left), 0, 0, 7 spare bytes ----
ents_init:
        db 1,0                      ; Goomba
        dw 224,160
        db 0,0,0
        times 7 db 0
        db 1,0                      ; Goomba
        dw 424,160
        db 0,0,0
        times 7 db 0
        db 2,0                      ; Koopa (between the pipes)
        dw 536,160
        db 0,0,0
        times 7 db 0
        db 1,0                      ; Goomba
        dw 704,160
        db 0,0,0
        times 7 db 0
        db 1,0                      ; Goomba
        dw 744,160
        db 0,0,0
        times 7 db 0
        db 2,0                      ; Koopa
        dw 768,160
        db 0,0,0
        times 7 db 0
        times (ENT_MAX-6)*ENT_SIZE db 0     ; free slots (mushrooms spawn here)

ents:       times ENT_MAX*ENT_SIZE db 0
level_orig: times MAP_SIZE db 0     ; original map snapshot
level_work: times MAP_SIZE db 0     ; working map restored by ResetMap
