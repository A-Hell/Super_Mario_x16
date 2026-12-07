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

        ; Wait for any key press before exiting
        xor ah, ah
        int 16h

        call RestoreTextMode        ; restore 80x25 text mode (03h)
        mov ax, 4C00h               ; clean DOS exit
        int 21h

%include "mod02vid.inc"
%include "mod03map.inc"
%include "data.inc"