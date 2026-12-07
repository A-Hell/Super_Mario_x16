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

        call SetMode13h             ; enter VGA Mode 13h (320x200, 256 colours)

        ; Draw sky background
        push word 0                 ; x
        push word 0                 ; y
        push word SCREEN_W          ; w
        push word SCREEN_H          ; h
        push word COL_SKY           ; colour
        call FillRect

        ; Draw level tile map at camera_x
        push word [camera_x]
        call DrawMap

        ; Phase 1 test: draw text using bitmap font
        push word 8                 ; x
        push word 4                 ; y
        push word test_str          ; string
        push word COL_WHITE         ; colour
        call DrawText

        ; Wait for any key press before exiting
        xor ah, ah
        int 16h

        call RestoreTextMode        ; restore 80x25 text mode (03h)
        mov ax, 4C00h               ; clean DOS exit
        int 21h

%include "mod02vid.inc"
%include "mod03map.inc"
%include "mod13hud.inc"
%include "data.inc"

test_str:   db "WORLD 1-1", 0