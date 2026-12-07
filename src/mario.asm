; mario.asm - Phase 5 Reset Support (Noor)
; Build (run this from the src folder):
;     nasm -f bin mario.asm -o MARIO.COM
        bits 16
        cpu 386
        org 100h

%include "constants.inc"

start:
        call ResetLevel             ; new-life reset: map, entity table, and camera
        mov ax, 4C00h
        int 21h

%include "module03_map.inc"
%include "module15_winlose.inc"
%include "data.inc"
