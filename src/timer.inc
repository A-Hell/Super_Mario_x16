; timer.inc - Module 8 (Phase 3): INT 1Ch timer interrupt and game clock
; Procedures: InstallTimer, RestoreTimer, TimerISR, WaitNextTick, UpdateClock

; ------------------------------------------------------------
; InstallTimer
; Purpose : Save the original INT 1Ch vector and install TimerISR.
; Inputs  : None
; Outputs : Saves old vector in old_int1c_off / old_int1c_seg
; Regs    : None changed
; ------------------------------------------------------------
InstallTimer:
        push ax
        push bx
        push dx
        push es

        mov ax, 351Ch               ; DOS Get Interrupt Vector (AL = 1Ch)
        int 21h                     ; returns ES:BX
        mov [old_int1c_off], bx
        mov [old_int1c_seg], es

        mov dx, TimerISR            ; DS:DX = CS:TimerISR
        mov ax, 251Ch               ; DOS Set Interrupt Vector (AL = 1Ch)
        int 21h

        pop es
        pop dx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; RestoreTimer
; Purpose : Restore the original BIOS INT 1Ch vector before exit.
; Inputs  : None (reads old_int1c_off / old_int1c_seg)
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
RestoreTimer:
        push ax
        push dx
        push ds

        mov dx, [old_int1c_off]     ; read offset while DS = CS
        mov ds, [old_int1c_seg]     ; load saved segment last
        mov ax, 251Ch               ; DOS Set Interrupt Vector (AL = 1Ch)
        int 21h

        pop ds
        pop dx
        pop ax
        ret

; ------------------------------------------------------------
; TimerISR
; Purpose : User timer hook (INT 1Ch, ~18.2 Hz). Increments tick_count
;           and chains to the original INT 1Ch handler.
; Inputs  : Hardware timer tick via BIOS INT 08h -> INT 1Ch
; Outputs : Increments tick_count
; Regs    : None changed
; ------------------------------------------------------------
TimerISR:
        inc word [cs:tick_count]    ; CS: prefix safe regardless of DS
        pushf                       ; simulate INT call for chained handler
        call far [cs:old_int1c_off]
        iret

; ------------------------------------------------------------
; WaitNextTick
; Purpose : Wait until TimerISR increments tick_count (no delay loops).
; Inputs  : None
; Outputs : Updates prev_tick
; Regs    : None changed
; ------------------------------------------------------------
WaitNextTick:
        push ax
.wait:
        mov ax, [tick_count]
        cmp ax, [prev_tick]
        je .wait
        mov [prev_tick], ax
        pop ax
        ret

; ------------------------------------------------------------
; UpdateClock
; Purpose : Count 18 ticks (~1 real second) and decrement game_time
;           from 300 down to 0.
; Inputs  : None
; Outputs : Updates sec_ticks and game_time
; Regs    : None changed
; ------------------------------------------------------------
UpdateClock:
        inc byte [sec_ticks]
        cmp byte [sec_ticks], 18    ; ~18.2 Hz -> 18 ticks per second
        jb .done
        mov byte [sec_ticks], 0
        cmp word [game_time], 0
        je .done
        dec word [game_time]
.done:
        ret
