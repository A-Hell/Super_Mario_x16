; physics.inc - Module 9 (Phase 2): 8.8 fixed-point math helpers
; Procedures: FP_ToInt, FP_Clamp, FP_MoveTowardsZero

; ------------------------------------------------------------
; FP_ToInt(val)
; Purpose : Extract signed whole-pixel integer from an 8.8 fixed-point word.
; Inputs  : [bp+4]=val (signed 8.8)
; Outputs : AX = signed integer pixel value
; Regs    : AX (output)
; ------------------------------------------------------------
FP_ToInt:
        push bp
        mov bp, sp
        mov ax, [bp+4]
        sar ax, 8                   ; arithmetic shift preserves sign
        pop bp
        ret 2

; ------------------------------------------------------------
; FP_Clamp(val, min_val, max_val)
; Purpose : Clamp signed 16-bit value to [min_val, max_val].
; Inputs  : [bp+8]=val, [bp+6]=min_val, [bp+4]=max_val
; Outputs : AX = clamped value
; Regs    : AX (output)
; ------------------------------------------------------------
FP_Clamp:
        push bp
        mov bp, sp
        mov ax, [bp+8]
        cmp ax, [bp+6]              ; val < min_val?
        jge .check_max
        mov ax, [bp+6]
        jmp .done
.check_max:
        cmp ax, [bp+4]              ; val > max_val?
        jle .done
        mov ax, [bp+4]
.done:
        pop bp
        ret 6

; ------------------------------------------------------------
; FP_MoveTowardsZero(val, step)
; Purpose : Apply friction by moving signed val toward 0 by step
;           without overshooting 0.
; Inputs  : [bp+6]=val (signed 8.8), [bp+4]=step (positive 8.8)
; Outputs : AX = updated signed 8.8 value
; Regs    : AX (output)
; ------------------------------------------------------------
FP_MoveTowardsZero:
        push bp
        mov bp, sp
        mov ax, [bp+6]
        cmp ax, 0
        je .done
        jl .neg_val

        ; val > 0: subtract step, stop at 0
        sub ax, [bp+4]
        jg .done
        xor ax, ax
        jmp .done

.neg_val:
        ; val < 0: add step, stop at 0
        add ax, [bp+4]
        jl .done
        xor ax, ax

.done:
        pop bp
        ret 4
