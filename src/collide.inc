; collide.inc - Module 10 (Phase 4): Tile collision and entity overlap
; Procedures: GetMarioHeight, MoveMarioAndCollide, RectOverlap,
;             CheckStompOrHurt, OnHeadHitBlock

; ------------------------------------------------------------
; GetMarioHeight
; Purpose : Return Mario's sprite/hitbox height (16 Small, 32 Super).
; Inputs  : Reads [hp]
; Outputs : AX = 16 or 32
; Regs    : AX (output)
; ------------------------------------------------------------
GetMarioHeight:
        mov ax, 16
        cmp byte [hp], 2
        jb .small
        mov ax, 32
.small:
        ret

; ------------------------------------------------------------
; CheckWallSide(side_x, y_top, height)
; Purpose : Return AX = 1 if any solid tile touches Mario's side edge
;           at (side_x, y_top+2), (side_x, y_top+height-2), or middle.
; Inputs  : [bp+8]=side_x, [bp+6]=y_top, [bp+4]=height
; Outputs : AX = 1 if blocked, 0 if clear
; Regs    : AX (output)
; ------------------------------------------------------------
CheckWallSide:
        push bp
        mov bp, sp
        push bx

        ; Top corner (+2 px inset)
        mov bx, [bp+6]
        add bx, 2
        push word [bp+8]
        push bx
        call IsSolid
        test ax, ax
        jnz .hit

        ; Bottom corner (-2 px inset)
        mov bx, [bp+6]
        add bx, [bp+4]
        sub bx, 2
        push word [bp+8]
        push bx
        call IsSolid
        test ax, ax
        jnz .hit

        ; Middle point when Super Mario (height == 32)
        cmp word [bp+4], 32
        jb .clear
        mov bx, [bp+6]
        add bx, 16
        push word [bp+8]
        push bx
        call IsSolid
        test ax, ax
        jnz .hit

.clear:
        xor ax, ax
        jmp .done
.hit:
        mov ax, 1
.done:
        pop bx
        pop bp
        ret 6

; ------------------------------------------------------------
; MoveMarioAndCollide
; Purpose : Move Mario horizontally then vertically (Section 5.6),
;           resolve solid tile collisions, detect head hits, landing,
;           pits (y >= 192), and flag pole (tile 12).
; Inputs  : Reads/updates mario_x, mario_y, mario_vx, mario_vy, mx_int, my_int
; Outputs : Updates position, velocities, on_ground, stomp_chain,
;           pit_fell, flag_touched
; Regs    : None changed
; ------------------------------------------------------------
MoveMarioAndCollide:
        push ax
        push bx
        push cx

        call GetMarioHeight
        mov cx, ax                  ; CX = Mario height (16 or 32)

        ; ---- 1. Horizontal move & wall collision ----
        mov ax, [mario_vx]
        add [mx_frac], al           ; add 8-bit fractional velocity
        mov al, ah
        cbw                         ; sign-extend whole-pixel delta
        adc [mx_int], ax            ; add whole pixels + carry

        mov ax, [mx_int]
        cmp ax, 0
        jge .check_right_end
        xor ax, ax
        mov [mx_int], ax
        mov byte [mx_frac], 0
        mov word [mario_vx], 0
        jmp .horiz_ready
.check_right_end:
        cmp ax, (MAP_W * 16) - 16   ; 944
        jle .horiz_ready
        mov ax, (MAP_W * 16) - 16
        mov [mx_int], ax
        mov byte [mx_frac], 0
        mov word [mario_vx], 0
.horiz_ready:

        cmp word [mario_vx], 0
        je near .vert_move
        jl near .moving_left

        ; Moving right: test right hitbox edge (mx_int + 13)
        mov bx, [mx_int]
        add bx, 13
        push bx
        push word [my_int]
        push cx
        call CheckWallSide
        test ax, ax
        jz near .vert_move

        and bx, 0FFF0h              ; snap left of wall tile: (tile_x) - 14
        sub bx, 14
        mov [mx_int], bx
        mov byte [mx_frac], 0
        mov word [mario_vx], 0
        jmp near .vert_move

.moving_left:
        ; Moving left: test left hitbox edge (mx_int + 2)
        mov bx, [mx_int]
        add bx, 2
        push bx
        push word [my_int]
        push cx
        call CheckWallSide
        test ax, ax
        jz near .vert_move

        and bx, 0FFF0h              ; snap right of wall tile: (tile_x + 16) - 2
        add bx, 14
        mov [mx_int], bx
        mov byte [mx_frac], 0
        mov word [mario_vx], 0

.vert_move:
        ; ---- 2. Vertical move & floor/head collision ----
        mov ax, [my_int]
        mov [prev_my_int], ax       ; save previous y for stomp test

        mov ax, [mario_vy]
        add [my_frac], al
        mov al, ah
        cbw
        adc [my_int], ax

        mov byte [on_ground], 0

        cmp word [mario_vy], 0
        jl near .rising
        jg near .falling

        ; vy == 0: check 1 pixel below feet to stay grounded
        mov bx, [my_int]
        add bx, cx
        mov ax, [mx_int]
        add ax, 2
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .stay_grounded
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz near .check_hazards
.stay_grounded:
        mov byte [on_ground], 1
        jmp near .check_hazards

.falling:
        mov bx, [my_int]
        add bx, cx
        dec bx                      ; bottom pixel y = my_int + height - 1
        mov ax, [mx_int]
        add ax, 2
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .landed
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .landed

        ; Also check 1 px below feet when already flush on a tile boundary
        mov ax, [my_int]
        add ax, cx
        test ax, 15
        jnz near .check_hazards
        mov bx, ax
        mov ax, [mx_int]
        add ax, 2
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .flush_landed
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz near .check_hazards

.flush_landed:
        sub bx, cx
        jmp .set_landed

.landed:
        and bx, 0FFF0h              ; top of floor tile
        sub bx, cx                  ; place feet on top of tile
.set_landed:
        mov [my_int], bx
        mov byte [my_frac], 0
        mov word [mario_vy], 0
        mov byte [on_ground], 1
        mov byte [stomp_chain], 0   ; reset stomp chain on landing
        jmp near .check_hazards

.rising:
        mov bx, [my_int]            ; head pixel y
        mov ax, [mx_int]
        add ax, 2
        push ax
        push bx
        call IsSolid
        test ax, ax
        jnz .head_hit
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz near .check_hazards

.head_hit:
        and bx, 0FFF0h
        add bx, 16                  ; snap head just below block
        mov [my_int], bx
        mov byte [my_frac], 0
        mov word [mario_vy], 0

        ; Trigger block under horizontal centre of Mario's head
        mov ax, [mx_int]
        add ax, 8
        mov bx, [my_int]
        dec bx
        push ax
        push bx
        call OnHeadHitBlock

.check_hazards:
        ; ---- 3. Pit check (y >= 192) ----
        cmp word [my_int], 192
        jl .check_flag
        mov byte [pit_fell], 1

.check_flag:
        ; ---- 4. Flag pole check (tile code 12) ----
        mov ax, [mx_int]
        add ax, 8
        mov bx, [my_int]
        add bx, cx
        dec bx                      ; Mario's feet y
        push ax
        push bx
        call GetTile
        cmp ax, 12
        jne .done
        mov byte [flag_touched], 1

.done:
        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; OnHeadHitBlock(px, py)
; Purpose : Hook called when Mario's head hits a solid tile from below.
;           Full brick/? block logic implemented in Module 12.
; Inputs  : [bp+6]=px, [bp+4]=py
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
OnHeadHitBlock:
        push bp
        mov bp, sp
        push word [bp+6]
        push word [bp+4]
        call HandleHeadHitBlock
        pop bp
        ret 4

; ------------------------------------------------------------
; RectOverlap(x1, y1, w1, h1, x2, y2, w2, h2)
; Purpose : Test whether two axis-aligned rectangles overlap.
; Inputs  : [bp+18]=x1, [bp+16]=y1, [bp+14]=w1, [bp+12]=h1,
;           [bp+10]=x2, [bp+8]=y2,  [bp+6]=w2,  [bp+4]=h2
; Outputs : AX = 1 if overlapping, 0 otherwise
; Regs    : AX (output)
; ------------------------------------------------------------
RectOverlap:
        push bp
        mov bp, sp
        push bx

        mov ax, [bp+18]             ; x1 < x2 + w2?
        mov bx, [bp+10]
        add bx, [bp+6]
        cmp ax, bx
        jge .no

        mov ax, [bp+18]             ; x1 + w1 > x2?
        add ax, [bp+14]
        cmp ax, [bp+10]
        jle .no

        mov ax, [bp+16]             ; y1 < y2 + h2?
        mov bx, [bp+8]
        add bx, [bp+4]
        cmp ax, bx
        jge .no

        mov ax, [bp+16]             ; y1 + h1 > y2?
        add ax, [bp+12]
        cmp ax, [bp+8]
        jle .no

        mov ax, 1
        jmp .done
.no:
        xor ax, ax
.done:
        pop bx
        pop bp
        ret 16

; ------------------------------------------------------------
; CheckStompOrHurt(enemy_y, enemy_h)
; Purpose : Decide stomp vs side/bottom hurt when overlapping an enemy.
;           Stomp iff mario_vy > 0 and prev feet <= enemy_y + enemy_h/2.
; Inputs  : [bp+6]=enemy_y, [bp+4]=enemy_h
; Outputs : AX = 1 if stomp, 0 if hurt
; Regs    : AX (output)
; ------------------------------------------------------------
CheckStompOrHurt:
        push bp
        mov bp, sp
        push bx

        cmp word [mario_vy], 0      ; must be moving downward
        jle .hurt

        call GetMarioHeight         ; AX = 16 or 32
        add ax, [prev_my_int]       ; AX = previous frame feet y
        mov bx, [bp+4]
        shr bx, 1                   ; enemy_h / 2
        add bx, [bp+6]              ; upper half boundary
        cmp ax, bx
        jg .hurt

        mov ax, 1
        jmp .done
.hurt:
        xor ax, ax
.done:
        pop bx
        pop bp
        ret 4
