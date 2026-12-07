; physics.inc - Module 9 (Phase 2 & 4): 8.8 fixed-point helpers & Mario physics
; Procedures: FP_ToInt, FP_Clamp, FP_MoveTowardsZero, UpdateMarioPhysics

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

; ------------------------------------------------------------
; UpdateMarioPhysics
; Purpose : Update Mario's 8.8 velocities (walk/run, braking, friction,
;           ground-only jump, variable jump height, gravity), facing,
;           and animation pose per Section 5.2 and Appendix A.5.
; Inputs  : Reads key_table, on_ground, jump_held_prev, mario_vx, mario_vy
; Outputs : Updates mario_vx, mario_vy, on_ground, jump_held_prev,
;           mario_facing, mario_pose
; Regs    : None changed
; ------------------------------------------------------------
UpdateMarioPhysics:
        push ax
        push bx
        push cx

        ; 1. Choose horizontal speed limit (walk vs run with Left Shift)
        mov bx, MAX_WALK
        cmp byte [key_table + KEY_LSHIFT], 1
        jne .check_right
        mov bx, MAX_RUN

.check_right:
        ; 2. Horizontal acceleration, braking, and friction
        mov ax, [mario_vx]
        cmp byte [key_table + KEY_RIGHT], 1
        jne .check_left

        mov byte [mario_facing], 0
        cmp ax, 0
        jge .accel_right
        add ax, WALK_ACCEL          ; extra step for faster braking
.accel_right:
        add ax, WALK_ACCEL
        jmp near .clamp_vx

.check_left:
        cmp byte [key_table + KEY_LEFT], 1
        jne .apply_friction

        mov byte [mario_facing], 1
        cmp ax, 0
        jle .accel_left
        sub ax, WALK_ACCEL          ; extra step for faster braking
.accel_left:
        sub ax, WALK_ACCEL
        jmp near .clamp_vx

.apply_friction:
        push ax
        push word FRICTION
        call FP_MoveTowardsZero

.clamp_vx:
        mov cx, bx
        neg cx                      ; CX = -max_speed
        push ax
        push cx
        push bx
        call FP_Clamp
        mov [mario_vx], ax

        ; 3. Ground-only jump and variable jump height
        mov al, [key_table + KEY_SPACE]
        cmp al, 1
        jne .space_released

        cmp byte [jump_held_prev], 0
        jne .after_jump
        cmp byte [on_ground], 1
        jne .after_jump
        mov word [mario_vy], JUMP_VEL
        mov byte [on_ground], 0
        push word 2200
        push word -180
        push word 4
        call PlaySound
        jmp .after_jump

.space_released:
        ; If rising faster than JUMP_CUT, cap upward speed to JUMP_CUT
        cmp word [mario_vy], JUMP_CUT
        jge .after_jump
        mov word [mario_vy], JUMP_CUT

.after_jump:
        mov al, [key_table + KEY_SPACE]
        mov [jump_held_prev], al

        ; 4. Gravity and fall-speed clamp
        mov ax, [mario_vy]
        add ax, GRAVITY
        push ax
        push word JUMP_VEL
        push word MAX_FALL
        call FP_Clamp
        mov [mario_vy], ax

        ; 5. Choose Mario pose: 2 = jump (in air), 1 = run, 0 = stand
        cmp byte [on_ground], 0
        jne .ground_pose
        mov byte [mario_pose], 2
        jmp .done_phys

.ground_pose:
        cmp word [mario_vx], 0
        je .stand_pose
        mov byte [mario_pose], 1
        jmp .done_phys

.stand_pose:
        mov byte [mario_pose], 0

.done_phys:
        pop cx
        pop bx
        pop ax
        ret
