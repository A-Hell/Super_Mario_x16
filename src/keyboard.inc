; keyboard.inc - Module 7 (Phase 3): INT 09h keyboard interrupt handler
; Procedures: InstallKeyboard, RestoreKeyboard, KeyboardISR

; ------------------------------------------------------------
; InstallKeyboard
; Purpose : Save the original INT 09h vector and install KeyboardISR.
; Inputs  : None
; Outputs : Saves old vector in old_int09_off / old_int09_seg
; Regs    : None changed
; ------------------------------------------------------------
InstallKeyboard:
        push ax
        push bx
        push dx
        push es

        mov ax, 3509h               ; DOS Get Interrupt Vector (AL = 09h)
        int 21h                     ; returns ES:BX
        mov [old_int09_off], bx
        mov [old_int09_seg], es

        mov dx, KeyboardISR         ; DS:DX = CS:KeyboardISR
        mov ax, 2509h               ; DOS Set Interrupt Vector (AL = 09h)
        int 21h

        pop es
        pop dx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; RestoreKeyboard
; Purpose : Restore the original BIOS INT 09h vector before exit.
; Inputs  : None (reads old_int09_off / old_int09_seg)
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
RestoreKeyboard:
        push ax
        push dx
        push ds

        mov dx, [old_int09_off]     ; read offset while DS = CS
        mov ds, [old_int09_seg]     ; load saved segment last
        mov ax, 2509h               ; DOS Set Interrupt Vector (AL = 09h)
        int 21h

        pop ds
        pop dx
        pop ax
        ret

; ------------------------------------------------------------
; KeyboardISR
; Purpose : Hardware interrupt handler for IRQ1 (INT 09h).
;           Reads scan code from port 60h, ignores E0h prefix,
;           updates key_table[code] (1 = held, 0 = released),
;           sends EOI to PIC (port 20h), and returns with IRET.
; Inputs  : Hardware IRQ1 (port 60h)
; Outputs : Updates key_table
; Regs    : None changed
; ------------------------------------------------------------
KeyboardISR:
        push ax
        push bx
        push ds

        push cs
        pop ds                      ; ensure DS points to our .COM segment

        in al, 60h                  ; read scan code from keyboard controller
        cmp al, 0E0h                ; extended key prefix?
        je .eoi                     ; ignore E0h; next IRQ has the actual code

        mov bl, al
        and bx, 007Fh               ; BX = scan code (0..127)
        test al, 80h                ; bit 7 set = key release
        jnz .released

        mov byte [key_table + bx], 1
        jmp .eoi

.released:
        mov byte [key_table + bx], 0

.eoi:
        mov al, 20h                 ; End of Interrupt command
        out 20h, al                 ; send EOI to master PIC

        pop ds
        pop bx
        pop ax
        iret
