; data.inc - Phase 1 variable groups and map buffers (Modules 1 & 3)

; ---- Video & Camera variables ----
drawseg:    dw VIDEO_SEG
fbseg:      dw 0                    ; off-screen frame buffer segment (Module 5)
frame:      dw 0                    ; frame counter for sprite blink (Module 4)
rowoff:     dw 0                    ; temp row offset for DrawSpriteRow (Module 4)
camera_x:   dw 0
mx_int:     dw 32                   ; Mario whole-pixel world x (Module 6)
mx_frac:    db 0                    ; Mario 8-bit fractional x (0..255)

; ---- Shared game variable groups ----
my_int:         dw 144              ; Mario whole-pixel world y (row 9 = 9*16)
my_frac:        db 0                ; Mario 8-bit fractional y (0..255)
mario_x:        dw 32 * 256         ; (legacy)
mario_y:        dw 144 * 256        ; (legacy)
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
mario_dead:     db 0                ; 1 when Mario dies (enemy, pit, time)
hp:             db 1
lives:          db 3                ; starting lives (max 99)
coins:          db 0                ; coin counter (0..99, 100 = +1 life)
score_lo:   dw 0                    ; 32-bit score low word (max 999,999)
score_hi:   dw 0                    ; 32-bit score high word
state:      db 0
menu_choice: db 0                   ; 0 = START GAME, 1 = EXIT (Phase 3 - Rayan)
lvl_choice:  db 0                   ; 0 = World 1-1, 1 = World 1-2 (Level Select)
current_level: db 1                 ; active level (1 or 2)
time_bonus:  dw 0                   ; level complete time*50 bonus (Phase 3 - Rayan)
state_timer: dw 0                   ; frame counter for timed states (Phase 5 - Rayan)
prev_up:     db 0                   ; edge-trigger state for Up arrow
prev_down:   db 0                   ; edge-trigger state for Down arrow
prev_enter:  db 0                   ; edge-trigger state for Enter
prev_esc:    db 0                   ; edge-trigger state for Esc
prev_p:      db 0                   ; edge-trigger state for P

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

; ---- Enemy table (Phase 2 & 4 - Rayan) ----
enemies:        times (MAX_ENEMIES * EN_SIZE) db 0

; Initial enemy layout (4 Goombas, 2 Koopas, 2 empty slots = 8 * 16 bytes)
; EN_X and EN_Y are whole-pixel world coordinates.
enemies_init:
        ; 0: Goomba at col 12
        db ENT_GOOMBA, ENS_IDLE
        dw 192, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 1: Goomba at col 18
        db ENT_GOOMBA, ENS_IDLE
        dw 288, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 2: Koopa at col 27
        db ENT_KOOPA, ENS_IDLE
        dw 432, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 3: Goomba at col 33
        db ENT_GOOMBA, ENS_IDLE
        dw 528, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 4: Koopa at col 45
        db ENT_KOOPA, ENS_IDLE
        dw 720, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 5: Goomba at col 48
        db ENT_GOOMBA, ENS_IDLE
        dw 768, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 6..7: unused slots
        times (2 * EN_SIZE) db 0

; World 1-2 initial enemy layout (4 Goombas, 2 Koopas, 2 empty slots)
enemies_init_2:
        ; 0: Goomba at col 8
        db ENT_GOOMBA, ENS_IDLE
        dw 128, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 1: Goomba at col 20
        db ENT_GOOMBA, ENS_IDLE
        dw 320, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 2: Koopa at col 26
        db ENT_KOOPA, ENS_IDLE
        dw 416, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 3: Goomba at col 35
        db ENT_GOOMBA, ENS_IDLE
        dw 560, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 4: Koopa at col 39
        db ENT_KOOPA, ENS_IDLE
        dw 624, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 5: Goomba at col 42
        db ENT_GOOMBA, ENS_IDLE
        dw 672, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 6..7: unused slots
        times (2 * EN_SIZE) db 0

; World 1-3 initial enemy layout (4 Goombas, 2 Koopas, 2 empty slots)
enemies_init_3:
        ; 0: Goomba at col 9
        db ENT_GOOMBA, ENS_IDLE
        dw 144, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 1: Goomba at col 22
        db ENT_GOOMBA, ENS_IDLE
        dw 352, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 2: Koopa at col 30
        db ENT_KOOPA, ENS_IDLE
        dw 480, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 3: Goomba at col 39
        db ENT_GOOMBA, ENS_IDLE
        dw 624, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 4: Koopa at col 42
        db ENT_KOOPA, ENS_IDLE
        dw 672, 144, KOOPA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 5: Goomba at col 45
        db ENT_GOOMBA, ENS_IDLE
        dw 720, 144, GOOMBA_SPD, 0
        db 0, 0, 0, 0, 0, 0
        ; 6..7: unused slots
        times (2 * EN_SIZE) db 0

; ---- Stomp chain points table (Section 5.4, Phase 2 - Rayan) ----
stomp_table: dw 100, 200, 400, 500, 800, 1000, 2000, 4000, 5000, 8000

; ---- Mushroom power-up state (Module 12, Phase 4 - Armaghan) ----
mush_active:    db 0                ; 1 = active on map, 0 = inactive
mush_x:         dw 0                ; whole-pixel world x (0..959)
mush_xfrac:     db 0                ; 8-bit fractional x (0..255)
mush_y:         dw 0                ; whole-pixel world y
mush_yfrac:     db 0                ; 8-bit fractional y (0..255)
mush_vx:        dw MUSH_SPD         ; 8.8 horizontal velocity
mush_vy:        dw 0                ; 8.8 vertical velocity
pop_coin_timer: db 0                ; frames left for block pop-up coin
pop_coin_x:     dw 0                ; pop-up coin world x (pixels)
pop_coin_y:     dw 0                ; pop-up coin world y (pixels)
flag_y:         dw 36               ; flag sprite world y on pole (36..128)

; ---- Score pop-ups (Bonus: 2 slots x 8 bytes: timer, pad, x, y, val) ----
POP_MAX         equ 2
POP_SIZE        equ 8
popups:         times (POP_MAX * POP_SIZE) db 0

; ---- PC speaker sound state (Bonus) ----
sfx_timer:      db 0
sfx_div:        dw 0
sfx_step:       dw 0

; ---- Saved high score (Bonus: HISCORE.DAT) ----
hi_lo:          dw 0                ; saved 32-bit high score low word
hi_hi:          dw 0                ; saved 32-bit high score high word
hi_file:        db "HISCORE.DAT", 0
