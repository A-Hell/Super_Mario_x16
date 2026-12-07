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
        call InitEnemies            ; initialize enemy table
        call InitSprites            ; convert ASCII sprites to palette indices
        call LoadHighScore          ; load saved high score from HISCORE.DAT
        call AllocFrameBuffer       ; reserve off-screen frame buffer (if available)
        call InstallKeyboard        ; hook INT 09h for multi-key input
        call InstallTimer           ; hook INT 1Ch for steady frame timing

        call SetMode13h             ; enter VGA Mode 13h (320x200, 256 colours)
        mov byte [state], ST_TITLE  ; start on Title screen

.loop:
        call WaitNextTick           ; wait for next INT 1Ch timer tick
        call UpdateSound            ; tick PC speaker sound effect
        call RunStateMachine        ; execute current state (Section 5.12)
        cmp byte [state], ST_EXIT
        jne near .loop

.exit:
        call StopSound              ; silence PC speaker before exit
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
%include "collide.inc"
%include "items.inc"
%include "enemies.inc"
%include "render.inc"
%include "keyboard.inc"
%include "timer.inc"
%include "sound.inc"
%include "mod13hud.inc"
%include "hiscore.inc"
%include "screens.inc"
%include "states.inc"
%include "data.inc"