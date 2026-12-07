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
        call InstallKeyboard        ; hook INT 09h for multi-key input
        call InstallTimer           ; hook INT 1Ch for steady frame timing

        call SetMode13h             ; enter VGA Mode 13h (320x200, 256 colours)

.loop:
        call WaitNextTick           ; wait for next INT 1Ch timer tick
        call UpdateClock            ; decrement game_time once per real second

        ; Exit when Esc is held in key_table
        cmp byte [key_table + KEY_ESC], 1
        je near .exit

        ; Clear frame buffer and draw level + live key states (Phase 3 test)
        push word COL_SKY
        call ClearFrame

        push word [camera_x]
        call DrawMap

        push word 8
        push word 4
        push word test_str
        push word COL_WHITE
        call DrawText

        ; Show Right, Shift, Space held states (1 = held, 0 = released)
        xor ah, ah
        mov al, [key_table + KEY_RIGHT]
        push word 104
        push word 4
        push ax
        push word 1
        push word COL_WHITE
        call DrawNumber

        xor ah, ah
        mov al, [key_table + KEY_LSHIFT]
        push word 120
        push word 4
        push ax
        push word 1
        push word COL_YELLOW
        call DrawNumber

        xor ah, ah
        mov al, [key_table + KEY_SPACE]
        push word 136
        push word 4
        push ax
        push word 1
        push word COL_LGREEN
        call DrawNumber

        ; Show 1-second countdown clock (Phase 3 Module 8 test)
        push word 168
        push word 4
        push word [game_time]
        push word 3
        push word COL_WHITE
        call DrawNumber

        ; Copy off-screen frame buffer to VGA memory if allocated
        cmp word [fbseg], 0
        je .no_flip
        call FlipFrame
.no_flip:
        jmp near .loop

.exit:
        call RestoreTimer           ; restore original INT 1Ch before DOS exit
        call RestoreKeyboard        ; restore original INT 09h before DOS exit
        call RestoreTextMode        ; restore 80x25 text mode (03h)
        mov ax, 4C00h               ; clean DOS exit
        int 21h

%include "mod02vid.inc"
%include "mod03map.inc"
%include "sprites.inc"
%include "framebuf.inc"
%include "camera.inc"
%include "physics.inc"
%include "keyboard.inc"
%include "timer.inc"
%include "mod13hud.inc"
%include "data.inc"

test_str:   db "WORLD 1-1", 0