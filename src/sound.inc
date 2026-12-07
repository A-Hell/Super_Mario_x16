; sound.inc - Bonus Feature: Non-blocking PC speaker sound effects
; Procedures: PlaySound, UpdateSound, StopSound

; ------------------------------------------------------------
; PlaySound(divisor, step, duration)
; Purpose : Start a non-blocking PC speaker tone/sweep via PIT Ch 2.
; Inputs  : [bp+8]=PIT divisor (1193180/Hz), [bp+6]=signed step/frame,
;           [bp+4]=duration in frames
; Outputs : Updates sfx_div, sfx_step, sfx_timer and enables speaker
; Regs    : None changed
; ------------------------------------------------------------
PlaySound:
        push bp
        mov bp, sp
        push ax

        mov ax, [bp+8]
        mov [sfx_div], ax
        mov ax, [bp+6]
        mov [sfx_step], ax
        mov al, [bp+4]
        mov [sfx_timer], al

        ; Program PIT Channel 2 (square wave mode 3, lobyte/hibyte)
        mov al, 0B6h
        out 43h, al
        mov ax, [sfx_div]
        out 42h, al
        mov al, ah
        out 42h, al

        ; Enable speaker gate (port 61h bits 0 and 1)
        in al, 61h
        or al, 03h
        out 61h, al

        pop ax
        pop bp
        ret 6

; ------------------------------------------------------------
; UpdateSound
; Purpose : Tick active sound effect once per frame, apply frequency
;           sweep, and silence speaker when done.
; Inputs  : Reads/updates sfx_timer, sfx_div, sfx_step
; Outputs : Updates PIT Ch 2 or stops speaker
; Regs    : None changed
; ------------------------------------------------------------
UpdateSound:
        cmp byte [sfx_timer], 0
        je .done

        push ax
        dec byte [sfx_timer]
        jz .stop

        mov ax, [sfx_div]
        add ax, [sfx_step]
        cmp ax, 150
        jae .chk_hi
        mov ax, 150
.chk_hi:
        cmp ax, 15000
        jbe .set_freq
        mov ax, 15000
.set_freq:
        mov [sfx_div], ax
        out 42h, al
        mov al, ah
        out 42h, al
        pop ax
        ret

.stop:
        pop ax
        call StopSound
.done:
        ret

; ------------------------------------------------------------
; StopSound
; Purpose : Turn off PC speaker immediately (safe on pause/exit).
; Inputs  : None
; Outputs : Clears sfx_timer and speaker bits on port 61h
; Regs    : None changed
; ------------------------------------------------------------
StopSound:
        push ax
        in al, 61h
        and al, 0FCh
        out 61h, al
        mov byte [sfx_timer], 0
        pop ax
        ret
