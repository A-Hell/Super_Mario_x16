; hiscore.inc - Bonus Feature: Saved high score in HISCORE.DAT
; Procedures: LoadHighScore, SaveHighScore, DrawHighScore

; ------------------------------------------------------------
; LoadHighScore
; Purpose : Read 32-bit high score (hi_lo, hi_hi) from HISCORE.DAT
;           via DOS INT 21h. Leaves 0 if the file does not exist yet.
; Inputs  : None
; Outputs : Updates hi_lo and hi_hi
; Regs    : None changed
; ------------------------------------------------------------
LoadHighScore:
        push ax
        push bx
        push cx
        push dx

        mov ax, 3D00h               ; DOS open file (read-only)
        mov dx, hi_file
        int 21h
        jc .done                    ; file does not exist yet

        mov bx, ax                  ; BX = file handle
        mov ah, 3Fh                 ; DOS read file
        mov cx, 4                   ; 4 bytes (hi_lo + hi_hi)
        mov dx, hi_lo
        int 21h

        mov ah, 3Eh                 ; DOS close file
        int 21h

.done:
        pop dx
        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; SaveHighScore
; Purpose : If current 32-bit score > saved high score, update
;           hi_hi:hi_lo and write HISCORE.DAT via DOS INT 21h.
; Inputs  : Reads score_hi/lo, hi_hi/lo
; Outputs : Updates hi_hi/lo and HISCORE.DAT if beaten
; Regs    : None changed
; ------------------------------------------------------------
SaveHighScore:
        push ax
        push bx
        push cx
        push dx

        mov ax, [score_hi]
        cmp ax, [hi_hi]
        jb .done
        ja .update
        mov ax, [score_lo]
        cmp ax, [hi_lo]
        jbe .done

.update:
        mov ax, [score_hi]
        mov [hi_hi], ax
        mov ax, [score_lo]
        mov [hi_lo], ax

        mov ah, 3Ch                 ; DOS create/truncate file
        xor cx, cx                  ; normal attribute
        mov dx, hi_file
        int 21h
        jc .done

        mov bx, ax                  ; BX = file handle
        mov ah, 40h                 ; DOS write file
        mov cx, 4                   ; 4 bytes (hi_lo + hi_hi)
        mov dx, hi_lo
        int 21h

        mov ah, 3Eh                 ; DOS close file
        int 21h

.done:
        pop dx
        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; DrawHighScore(x, y, colour)
; Purpose : Draw saved 32-bit high score (hi_hi:hi_lo) as 6 digits.
; Inputs  : [bp+8]=x, [bp+6]=y, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawHighScore:
        push bp
        mov bp, sp
        push word [bp+8]
        push word [bp+6]
        push word [hi_hi]
        push word [hi_lo]
        push word [bp+4]
        call DrawScoreVal
        pop bp
        ret 6
