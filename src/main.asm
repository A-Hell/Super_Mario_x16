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

        ; Clear screen/frame buffer to sky colour
        push word COL_SKY
        call ClearFrame

        ; Draw level tile map at camera_x
        push word [camera_x]
        call DrawMap

        ; Draw Mario sprite at starting position
        push word [mx_int]          ; x
        push word 144               ; y (standing on row 9: 9*16 = 144)
        push word spr_mario_stand   ; sprite address
        push word 0                 ; flags
        call DrawSprite

        ; Phase 1 test: draw text and number using bitmap font
        push word 8                 ; x
        push word 4                 ; y
        push word test_str          ; string
        push word COL_WHITE         ; colour
        call DrawText

        push word 120               ; x
        push word 4                 ; y
        push word 300               ; value
        push word 3                 ; min_digits
        push word COL_WHITE         ; colour
        call DrawNumber

        ; Copy off-screen frame buffer to VGA memory if allocated
        cmp word [fbseg], 0
        je .no_flip
        call FlipFrame
.no_flip:

        ; Wait for any key press before exiting
        xor ah, ah
        int 16h

        call RestoreTextMode        ; restore 80x25 text mode (03h)
        mov ax, 4C00h               ; clean DOS exit
        int 21h

%include "mod02vid.inc"
%include "mod03map.inc"
%include "module04_sprites.inc"
%include "module05_framebuffer.inc"
%include "module06_camera.inc"
%include "mod13hud.inc"
%include "data.inc"

test_str:   db "WORLD 1-1", 0