; const.inc - Phase 1 constants (Module 1 & Module 2)

; Video / Screen constants
VIDEO_SEG   equ 0A000h
SCREEN_W    equ 320
SCREEN_H    equ 200

; Level Map constants
MAP_W       equ 60
MAP_H       equ 12
MAP_SIZE    equ MAP_W*MAP_H
MAX_CAM     equ (MAP_W*16)-320      ; 640
CHARSET_LEN equ 13

; Palette indices (default VGA Mode 13h palette)
COL_SKY     equ 9
COL_BLACK   equ 16
COL_BLUE    equ 1
COL_GREEN   equ 2
COL_RED     equ 4
COL_BROWN   equ 6
COL_LGRAY   equ 7
COL_DGRAY   equ 8
COL_LGREEN  equ 10
COL_YELLOW  equ 14
COL_WHITE   equ 15

; Keyboard scan codes (Appendix A.3, Phase 1 - Armaghan)
KEY_ESC     equ 01h
KEY_ENTER   equ 1Ch
KEY_P       equ 19h
KEY_LSHIFT  equ 2Ah
KEY_SPACE   equ 39h
KEY_UP      equ 48h
KEY_LEFT    equ 4Bh
KEY_RIGHT   equ 4Dh
KEY_DOWN    equ 50h

; Sprite constants & flags (Module 4 - Noor)
SPR_NCHARS  equ 9
F_MIRROR    equ 1
F_STRETCH   equ 2
F_BLINK     equ 4
