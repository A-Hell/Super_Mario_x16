; mario.asm - Super Mario Engine: Phase 1 Foundation (Module 1: program skeleton)
; Build (run build.bat from any folder):
;     nasm -f bin mario.asm -o MARIO.COM
        bits 16
        cpu 386
        org 100h

%include "const.inc"

; ============================================================
; MODULE 1: PROGRAM SKELETON (PHASE 1)
; ============================================================
start:
        call InitMap
        call ResetMap
        call InitSprites            ; convert ASCII sprites to palette indices
        call AllocFrameBuffer       ; reserve off-screen frame buffer (if available)

        call SetMode13h             ; enter VGA Mode 13h (320x200, 256 colours)

.loop:
        ; Wait for next BIOS timer tick (0040h:006Ch) for steady pacing
        mov ax, 0040h
        mov es, ax
        mov ax, [es:006Ch]
        cmp ax, [last_tick]
        je .loop
        mov [last_tick], ax

        ; Exit early if any key was pressed
        mov ah, 01h
        int 16h
        jnz near .consume_exit

        ; Move Mario right using 8.8 fixed-point walk speed
        mov ax, [test_x_fp]
        add ax, MAX_WALK
        mov [test_x_fp], ax

        push ax
        call FP_ToInt               ; AX = whole-pixel world x
        mov [mx_int], ax

        call UpdateCamera           ; update camera_x per Section 5.3

        ; Clear frame buffer and draw level + Mario + HUD numbers
        push word COL_SKY
        call ClearFrame

        push word [camera_x]
        call DrawMap

        mov ax, [mx_int]
        sub ax, [camera_x]          ; screen_x = world_x - camera_x
        push ax                     ; x
        push word 144               ; y (row 9: 9*16 = 144)
        push word spr_mario_run     ; sprite address
        push word 0                 ; flags
        call DrawSprite

        ; Show live world X and camera X for Phase 2 verification
        push word 8
        push word 4
        push word test_str
        push word COL_WHITE
        call DrawText

        push word 104
        push word 4
        push word [mx_int]
        push word 3
        push word COL_WHITE
        call DrawNumber

        push word 144
        push word 4
        push word [camera_x]
        push word 3
        push word COL_YELLOW
        call DrawNumber

        ; Copy off-screen frame buffer to VGA memory if allocated
        cmp word [fbseg], 0
        je .no_flip
        call FlipFrame
.no_flip:

        ; Stop once Mario reaches the end of the 60-tile level (944)
        cmp word [mx_int], 944
        jb near .loop

        ; Wait for any key press before exiting
        xor ah, ah
        int 16h
        jmp .exit

.consume_exit:
        xor ah, ah
        int 16h

.exit:
        call RestoreTextMode        ; restore 80x25 text mode (03h)
        mov ax, 4C00h               ; clean DOS exit
        int 21h

%include "mod02vid.inc"
%include "mod03map.inc"
%include "sprites.inc"
%include "framebuf.inc"
%include "camera.inc"
%include "physics.inc"
%include "mod13hud.inc"
%include "data.inc"

test_str:   db "WORLD 1-1", 0
test_x_fp:  dw 32 * 256             ; 8.8 fixed-point world x for Phase 2 test rig
last_tick:  dw 0                    ; last BIOS tick for frame pacing