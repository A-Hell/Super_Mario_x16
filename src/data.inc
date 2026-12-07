; data.inc - Phase 1 variable groups and map buffers (Modules 1 & 3)

; ---- Video & Camera variables ----
drawseg:    dw VIDEO_SEG
camera_x:   dw 0

; ---- Shared game variable groups ----
mario_x:    dw 32
mario_y:    dw 160
hp:         db 1
score:      dw 0
state:      db 0

; ---- Level map buffers (Module 3) ----
level_orig: times MAP_SIZE db 0     ; never modified after InitMap
level_work: times MAP_SIZE db 0     ; working copy reset by ResetMap

; ---- Keyboard state table (Phase 1 - Armaghan) ----
key_table:  times 128 db 0          ; 1 byte per scan code (1 = held, 0 = released)
