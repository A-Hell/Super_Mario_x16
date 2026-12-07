; data.inc - Phase 1 variable groups and map buffers (Modules 1 & 3)

; ---- Video & Camera variables ----
drawseg:    dw VIDEO_SEG
fbseg:      dw 0                    ; off-screen frame buffer segment (Module 5)
frame:      dw 0                    ; frame counter for sprite blink (Module 4)
rowoff:     dw 0                    ; temp row offset for DrawSpriteRow (Module 4)
camera_x:   dw 0
mx_int:     dw 32                   ; Mario whole-pixel world x (Module 6)

; ---- Shared game variable groups ----
my_int:         dw 144              ; Mario whole-pixel world y (row 9 = 9*16)
mario_x:        dw 32 * 256         ; 8.8 fixed-point world x
mario_y:        dw 144 * 256        ; 8.8 fixed-point world y
mario_vx:       dw 0                ; 8.8 horizontal velocity
mario_vy:       dw 0                ; 8.8 vertical velocity
on_ground:      db 1                ; 1 = standing on solid ground, 0 = in air
mario_facing:   db 0                ; 0 = facing right, 1 = facing left
mario_pose:     db 0                ; 0 = stand, 1 = run, 2 = jump
invuln_timer:   db 0                ; 2-second invulnerability counter (frames)
stomp_chain:    db 0                ; consecutive stomps in one jump
jump_held_prev: db 0                ; previous frame Space state (no auto-jump)
prev_my_int:    dw 144              ; previous frame my_int (for stomp test)
flag_touched:   db 0                ; 1 when Mario overlaps flag pole tile
pit_fell:       db 0                ; 1 when Mario falls below map (y >= 192)
hp:             db 1
lives:          db 3                ; starting lives (max 99)
coins:          db 0                ; coin counter (0..99, 100 = +1 life)
score_lo:   dw 0                    ; 32-bit score low word (max 999,999)
score_hi:   dw 0                    ; 32-bit score high word
state:      db 0
menu_choice: db 0                   ; 0 = START GAME, 1 = EXIT (Phase 3 - Rayan)
time_bonus:  dw 0                   ; level complete time*50 bonus (Phase 3 - Rayan)

; ---- Level map buffers (Module 3) ----
level_orig: times MAP_SIZE db 0     ; never modified after InitMap
level_work: times MAP_SIZE db 0     ; working copy reset by ResetMap

; ---- Keyboard state table (Phase 1 & 3 - Armaghan) ----
key_table:      times 128 db 0      ; 1 byte per scan code (1 = held, 0 = released)
old_int09_off:  dw 0                ; saved original INT 09h offset
old_int09_seg:  dw 0                ; saved original INT 09h segment

; ---- Timer & game clock (Phase 3 - Armaghan) ----
old_int1c_off:  dw 0                ; saved original INT 1Ch offset (must precede seg)
old_int1c_seg:  dw 0                ; saved original INT 1Ch segment
tick_count:     dw 0                ; incremented by TimerISR (~18.2 Hz)
prev_tick:      dw 0                ; last tick processed by WaitNextTick
sec_ticks:      db 0                ; sub-second tick counter (0..17)
game_time:      dw 300              ; countdown clock in seconds (300..0)

; ---- Enemy table (Phase 2 - Rayan) ----
enemies:    times (MAX_ENEMIES * EN_SIZE) db 0

; ---- Stomp chain points table (Section 5.4, Phase 2 - Rayan) ----
stomp_table: dw 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000

; ---- Mushroom power-up state (Module 12, Phase 4 - Armaghan) ----
mush_active:    db 0                ; 1 = active on map, 0 = inactive
mush_x:         dw 0                ; 8.8 fixed-point world x
mush_y:         dw 0                ; 8.8 fixed-point world y
mush_vx:        dw MUSH_SPD         ; 8.8 horizontal velocity
mush_vy:        dw 0                ; 8.8 vertical velocity
