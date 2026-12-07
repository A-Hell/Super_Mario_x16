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
KEY_T       equ 14h                 ; debug key: set time to 5 s
KEY_C       equ 2Eh                 ; debug key: set coins to 99

; Sprite constants & flags (Module 4 - Noor)
SPR_NCHARS  equ 12
F_MIRROR    equ 1
F_STRETCH   equ 2
F_BLINK     equ 4

; Enemy record layout & constants (Phase 2 - Rayan)
MAX_ENEMIES equ 8
EN_SIZE     equ 16                  ; 16 bytes per enemy (index * 16 = shl 4)

EN_TYPE     equ 0                   ; byte: 0=none, 1=goomba, 2=koopa
EN_STATE    equ 1                   ; byte: 0=idle, 1=walk, 2=flat/shell, 3=slide
EN_X        equ 2                   ; word: 8.8 fixed-point world x
EN_Y        equ 4                   ; word: 8.8 fixed-point world y
EN_VX       equ 6                   ; word: 8.8 horizontal speed
EN_VY       equ 8                   ; word: 8.8 vertical speed
EN_DIR      equ 10                  ; byte: 0=left, 1=right
EN_TIMER    equ 11                  ; byte: flat Goomba / shell grace timer
EN_XFRAC    equ 12                  ; byte: 8-bit fractional x (0..255)
EN_YFRAC    equ 13                  ; byte: 8-bit fractional y (0..255)

ENT_NONE    equ 0
ENT_GOOMBA  equ 1
ENT_KOOPA   equ 2

ENS_IDLE    equ 0
ENS_WALK    equ 1
ENS_FLAT    equ 2
ENS_SHELL   equ 2
ENS_SLIDE   equ 3

; Score limit constants (999,999 = 000F423Fh, Phase 2 - Rayan)
MAX_SCORE_HI equ 000Fh
MAX_SCORE_LO equ 423Fh

; Physics constants in 8.8 fixed-point (Appendix A.5)
WALK_ACCEL  equ 0020h               ; 0.125 px/frame
FRICTION    equ 0040h               ; 0.25 px/frame (crisp stop at 18.2 Hz)
MAX_WALK    equ 0180h               ; 1.5 px/frame
MAX_RUN     equ 0280h               ; 2.5 px/frame (hold Left Shift)
GRAVITY     equ 0040h               ; 0.25 px/frame
JUMP_VEL    equ 0FA80h              ; -5.5 px/frame
JUMP_CUT    equ 0FE00h              ; -2.0 px/frame
MAX_FALL    equ 0400h               ; 4.0 px/frame
STOMP_VEL   equ 0FD00h              ; -3.0 px/frame
GOOMBA_SPD  equ 0080h               ; 0.5 px/frame
KOOPA_SPD   equ 00C0h               ; 0.75 px/frame
SHELL_SPD   equ 0300h               ; 3.0 px/frame
MUSH_SPD    equ 0100h               ; 1.0 px/frame

; Game state machine constants (Section 5.12, Phase 5)
ST_TITLE    equ 0
ST_PLAYING  equ 1
ST_PAUSED   equ 2
ST_DYING    equ 3
ST_LIFELOST equ 4
ST_WIN      equ 5
ST_COMPLETE equ 6
ST_GAMEOVER equ 7
ST_EXIT     equ 8
ST_LVLSEL   equ 9
