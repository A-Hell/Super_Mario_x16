; enemies.inc - Module 11 (Phase 4): Enemies, shells, and damage rules
; Procedures: InitEnemies, HurtMario, AwardStompPoints,
;             UpdateEnemies, CheckEnemyCollisions

; ------------------------------------------------------------
; InitEnemies
; Purpose : Copy enemies_init into enemies using REP MOVSB.
; Inputs  : None
; Outputs : Restores enemies table to level start state
; Regs    : None changed
; ------------------------------------------------------------
InitEnemies:
        push cx
        push si
        push di
        push es

        push ds
        pop es
        mov si, enemies_init
        cmp byte [current_level], 2
        je .lvl2
        cmp byte [current_level], 3
        je .lvl3
        jmp .copy
.lvl2:  mov si, enemies_init_2
        jmp .copy
.lvl3:  mov si, enemies_init_3
.copy:
        mov di, enemies
        mov cx, MAX_ENEMIES * EN_SIZE
        cld
        rep movsb

        pop es
        pop di
        pop si
        pop cx
        ret

; ------------------------------------------------------------
; HurtMario
; Purpose : Apply enemy/shell damage per Section 5.7.
;           Super (hp=2) -> Small (hp=1), feet fixed, 2s invuln (36 frames).
;           Small (hp=1) -> mario_dead = 1.
; Inputs  : Reads invuln_timer, hp
; Outputs : Updates hp, invuln_timer, my_int, mario_y, or mario_dead
; Regs    : None changed
; ------------------------------------------------------------
HurtMario:
        cmp byte [invuln_timer], 0
        jne .done

        cmp byte [hp], 2
        jb .die

        mov byte [hp], 1
        mov byte [invuln_timer], 60 ; 2 seconds at 30 Hz
        add word [my_int], 16       ; keep feet fixed (height 32 -> 16)
        push word 2600
        push word 350
        push word 5
        call PlaySound
        push ax
        mov ax, [my_int]
        shl ax, 8
        mov [mario_y], ax
        pop ax
        jmp .done

.die:
        mov byte [hp], 0
        mov byte [mario_dead], 1
.done:
        ret

; ------------------------------------------------------------
; AwardStompPoints
; Purpose : Award stomp chain points from stomp_table (or +1 life on 11+),
;           then increment stomp_chain.
; Inputs  : Reads stomp_chain
; Outputs : Updates score or lives, increments stomp_chain
; Regs    : None changed
; ------------------------------------------------------------
AwardStompPoints:
        push ax
        push bx

        xor bh, bh
        mov bl, [stomp_chain]
        cmp bl, 10                  ; 11th+ stomp (0-indexed >= 10) = 1-UP
        jae .one_up

        shl bx, 1
        push word [stomp_table + bx]
        call AddScore
        push word [mx_int]
        push word [my_int]
        push word [stomp_table + bx]
        call SpawnPopup
        jmp .inc_chain

.one_up:
        cmp byte [lives], 99
        jae .inc_chain
        inc byte [lives]

.inc_chain:
        inc byte [stomp_chain]
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; UpdateEnemies
; Purpose : Activate, move, turn, apply gravity, handle timers and
;           sliding-shell kills for all enemies (Section 5.5).
; Inputs  : Reads/updates enemies table and camera_x
; Outputs : Updates enemy positions, states, timers, score
; Regs    : None changed
; ------------------------------------------------------------
UpdateEnemies:
        push ax
        push bx
        push cx
        push dx
        push si
        push di

        mov si, enemies
        mov cx, MAX_ENEMIES

.loop:
        mov al, [si + EN_TYPE]
        cmp al, ENT_NONE
        je near .next

        mov al, [si + EN_STATE]
        cmp al, ENS_IDLE
        jne .chk_flat

        ; Activate when within 1 tile (336 px) of screen right
        mov ax, [si + EN_X]
        mov bx, [camera_x]
        add bx, SCREEN_W + 16
        cmp ax, bx
        jg near .next
        mov byte [si + EN_STATE], ENS_WALK
        jmp near .next

.chk_flat:
        cmp al, ENS_FLAT
        jne .chk_active
        ; Flat Goomba or stationary shell: decrement timer
        cmp byte [si + EN_TIMER], 0
        je .chk_goomba_done
        dec byte [si + EN_TIMER]
        jmp near .next
.chk_goomba_done:
        cmp byte [si + EN_TYPE], ENT_GOOMBA
        jne near .next
        mov byte [si + EN_TYPE], ENT_NONE
        jmp near .next

.chk_active:
        ; ENS_WALK or ENS_SLIDE: decrement kick grace if any
        cmp byte [si + EN_TIMER], 0
        je .move_h
        dec byte [si + EN_TIMER]

.move_h:
        mov ax, [si + EN_VX]
        cmp byte [si + EN_DIR], 0
        jne .add_vx
        neg ax                      ; moving left
.add_vx:
        add [si + EN_XFRAC], al
        mov al, ah
        cbw
        adc [si + EN_X], ax

        mov dx, [si + EN_X]         ; DX = enemy x_int

        ; Remove if > 32 px left of camera
        mov bx, [camera_x]
        sub bx, 32
        cmp dx, bx
        jl near .remove

        mov bx, [si + EN_Y]         ; BX = enemy y_int

        ; Wall check in direction of travel
        mov ax, dx
        cmp byte [si + EN_DIR], 0
        je .wall_left
        add ax, 15
.wall_left:
        add bx, 8                   ; mid-height
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz .chk_koopa_edge

        ; Snap enemy X out of solid wall before reversing direction
        cmp byte [si + EN_DIR], 0
        je .snap_left
        mov ax, [si + EN_X]
        add ax, 15
        and ax, 0FFF0h
        sub ax, 16
        jmp .apply_snap
.snap_left:
        mov ax, [si + EN_X]
        and ax, 0FFF0h
        add ax, 16
.apply_snap:
        mov [si + EN_X], ax
        mov byte [si + EN_XFRAC], 0
        mov dx, ax
        xor byte [si + EN_DIR], 1   ; reverse direction
        jmp near .move_v

.chk_koopa_edge:
        ; Walking Koopa turns around at platform edges (only when grounded)
        cmp byte [si + EN_TYPE], ENT_KOOPA
        jne .chk_enemy_bump
        cmp byte [si + EN_STATE], ENS_WALK
        jne .chk_enemy_bump
        cmp word [si + EN_VY], 0
        jne .chk_enemy_bump

        mov ax, dx
        cmp byte [si + EN_DIR], 0
        je .edge_left
        add ax, 16
        jmp .edge_test
.edge_left:
        dec ax
.edge_test:
        mov bx, [si + EN_Y]
        add bx, 16                  ; 1 px below feet
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .chk_enemy_bump
        xor byte [si + EN_DIR], 1   ; turn at ledge

.chk_enemy_bump:
        ; Walking Goomba/Koopa turns around when bumping another active enemy
        cmp byte [si + EN_STATE], ENS_WALK
        jne near .move_v

        mov di, enemies
        mov dx, MAX_ENEMIES
.bump_loop:
        cmp di, si
        je near .bump_next
        cmp byte [di + EN_TYPE], ENT_NONE
        je near .bump_next
        cmp byte [di + EN_STATE], ENS_IDLE
        je near .bump_next
        cmp byte [di + EN_TYPE], ENT_GOOMBA
        jne .bump_rect
        cmp byte [di + EN_STATE], ENS_FLAT
        je near .bump_next

.bump_rect:
        push word [si + EN_X]
        push word [si + EN_Y]
        push word 16
        push word 16
        push word [di + EN_X]
        push word [di + EN_Y]
        push word 16
        push word 16
        call RectOverlap
        test ax, ax
        jz .bump_next

        ; Separate and face away from each other
        mov ax, [si + EN_X]
        cmp ax, [di + EN_X]
        jge .bump_right
        mov byte [si + EN_DIR], 0
        dec word [si + EN_X]
        cmp byte [di + EN_STATE], ENS_WALK
        jne .move_v
        mov byte [di + EN_DIR], 1
        jmp .move_v

.bump_right:
        mov byte [si + EN_DIR], 1
        inc word [si + EN_X]
        cmp byte [di + EN_STATE], ENS_WALK
        jne .move_v
        mov byte [di + EN_DIR], 0
        jmp .move_v

.bump_next:
        add di, EN_SIZE
        dec dx
        jnz near .bump_loop

.move_v:
        mov ax, [si + EN_VY]
        add ax, GRAVITY
        push ax
        push word 0
        push word MAX_FALL
        call FP_Clamp
        mov [si + EN_VY], ax

        add [si + EN_YFRAC], al
        mov al, ah
        cbw
        adc [si + EN_Y], ax
        mov ax, [si + EN_Y]         ; AX = new y_int

        cmp ax, 192                 ; fell in pit?
        jge near .remove

        mov bx, ax
        add bx, 15                  ; feet y
        mov ax, [si + EN_X]
        add ax, 8                   ; centre x
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz .chk_shell_kills

        and bx, 0FFF0h
        sub bx, 16
        mov [si + EN_Y], bx
        mov byte [si + EN_YFRAC], 0
        mov word [si + EN_VY], 0

.chk_shell_kills:
        cmp byte [si + EN_STATE], ENS_SLIDE
        jne near .next

        ; Sliding shell kills any Goomba or Koopa it touches (+500)
        mov di, enemies
        mov dx, MAX_ENEMIES
.kill_loop:
        cmp di, si
        je near .kill_next
        cmp byte [di + EN_TYPE], ENT_NONE
        je near .kill_next
        cmp byte [di + EN_STATE], ENS_FLAT
        je near .kill_next

        push word [si + EN_X]
        push word [si + EN_Y]
        push word 16
        push word 16

        push word [di + EN_X]
        push word [di + EN_Y]
        push word 16
        push word 16
        call RectOverlap
        test ax, ax
        jz .kill_next

        mov byte [di + EN_TYPE], ENT_NONE
        push word 500
        call AddScore
        push word [di + EN_X]
        push word [di + EN_Y]
        push word 500
        call SpawnPopup
        push word 1800
        push word 250
        push word 3
        call PlaySound

.kill_next:
        add di, EN_SIZE
        dec dx
        jnz near .kill_loop
        jmp .next

.remove:
        mov byte [si + EN_TYPE], ENT_NONE

.next:
        add si, EN_SIZE
        dec cx
        jnz near .loop

        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; CheckEnemyCollisions
; Purpose : Resolve Mario vs enemies/shells (stomp, kick, hurt).
; Inputs  : Reads enemies table, mx_int, my_int, hp, invuln_timer
; Outputs : Updates enemies, score, mario_vy, hp, invuln_timer, mario_dead
; Regs    : None changed
; ------------------------------------------------------------
CheckEnemyCollisions:
        push ax
        push bx
        push cx
        push dx
        push si

        call GetMarioHeight
        mov dx, ax                  ; DX = Mario height (16 or 32)
        mov si, enemies
        mov cx, MAX_ENEMIES

.loop:
        cmp byte [si + EN_TYPE], ENT_NONE
        je near .next

        ; Ignore flat Goomba
        cmp byte [si + EN_TYPE], ENT_GOOMBA
        jne .chk_overlap
        cmp byte [si + EN_STATE], ENS_FLAT
        je near .next

.chk_overlap:
        mov ax, [mx_int]
        add ax, 2
        push ax                     ; Mario x1
        push word [my_int]          ; Mario y1
        push word 12                ; Mario w1
        push dx                     ; Mario h1

        push word [si + EN_X]       ; Enemy x2
        mov bx, [si + EN_Y]         ; save Enemy y2 in BX
        push bx                     ; Enemy y2
        push word 16                ; Enemy w2
        push word 16                ; Enemy h2
        call RectOverlap
        test ax, ax
        jz near .next

        ; Stationary Koopa shell: kick (+400) with 8-frame grace
        cmp byte [si + EN_TYPE], ENT_KOOPA
        jne .stomp_or_hurt
        cmp byte [si + EN_STATE], ENS_SHELL
        jne .stomp_or_hurt
        cmp byte [si + EN_TIMER], 0
        jne near .next

        mov byte [si + EN_STATE], ENS_SLIDE
        mov word [si + EN_VX], SHELL_SPD
        mov byte [si + EN_TIMER], 8
        mov byte [si + EN_DIR], 1   ; kick right by default
        mov ax, [si + EN_X]
        cmp [mx_int], ax
        jl .kick_done
        mov byte [si + EN_DIR], 0   ; Mario is to the right -> kick left
.kick_done:
        ; If Mario was falling onto the shell, give him a bounce to clear it
        cmp word [mario_vy], 0
        jle .kick_score
        mov word [mario_vy], STOMP_VEL
        mov byte [on_ground], 0
.kick_score:
        push word 400
        call AddScore
        push word [si + EN_X]
        push word [si + EN_Y]
        push word 400
        call SpawnPopup
        push word 1800
        push word 250
        push word 3
        call PlaySound
        jmp near .next

.stomp_or_hurt:
        push bx                     ; enemy_y
        push word 16                ; enemy_h
        call CheckStompOrHurt
        test ax, ax
        jz .hurt

        ; Stomp succeeded!
        mov word [mario_vy], STOMP_VEL
        mov byte [on_ground], 0
        call AwardStompPoints
        push word 1800
        push word 250
        push word 3
        call PlaySound

        cmp byte [si + EN_TYPE], ENT_GOOMBA
        jne .koopa_stomped
        mov byte [si + EN_STATE], ENS_FLAT
        mov byte [si + EN_TIMER], 30 ; 1 second at 30 Hz
        jmp .next

.koopa_stomped:
        mov byte [si + EN_STATE], ENS_SHELL
        mov word [si + EN_VX], 0
        mov byte [si + EN_TIMER], 8
        jmp .next

.hurt:
        ; Ignore hurt during shell kick grace
        cmp byte [si + EN_TIMER], 0
        jne .next
        call HurtMario

.next:
        add si, EN_SIZE
        dec cx
        jnz near .loop

        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        ret
