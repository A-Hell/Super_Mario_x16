; render.inc - Phase 4 Rendering Hooks (adapted from Noor's module14_states.inc)
; Procedures: DrawEntities, DrawMario, DrawWorld

; ------------------------------------------------------------
; DrawEntities
; Purpose : Draw active mushroom and enemies/shells through camera_x
;           only when -16 < screen_x < 320.
; Inputs  : Reads mush_*, enemies, camera_x, frame
; Outputs : None (draws into [drawseg])
; Regs    : None changed
; ------------------------------------------------------------
DrawEntities:
        push ax
        push bx
        push cx
        push dx
        push si
        push di

        ; 1. Draw active pop-up coin from bumped '?' block
        cmp byte [pop_coin_timer], 0
        je .chk_flag
        mov ax, [pop_coin_x]
        sub ax, [camera_x]
        cmp ax, -16
        jle .chk_flag
        cmp ax, SCREEN_W
        jge .chk_flag
        mov bx, spr_coin
        test byte [frame], 2
        jz .draw_pop
        mov bx, spr_coin_spin
.draw_pop:
        push ax
        push word [pop_coin_y]
        push bx
        push word 0
        call DrawSprite

.chk_flag:
        ; Draw the flag pennant on the pole (col 57, x = 57*16 - 8 = 904)
        mov ax, (57 * 16) - 8
        sub ax, [camera_x]
        cmp ax, -16
        jle .chk_mush
        cmp ax, SCREEN_W
        jge .chk_mush
        push ax
        push word [flag_y]
        push word spr_flag
        push word 0
        call DrawSprite

.chk_mush:
        ; 2. Draw active mushroom item (if on screen)
        cmp byte [mush_active], 1
        jne .enemies
        mov ax, [mush_x]
        sub ax, [camera_x]
        cmp ax, -16
        jle .enemies
        cmp ax, SCREEN_W
        jge .enemies
        mov bx, ax
        push bx                     ; screen_x
        push word [mush_y]          ; screen_y
        push word spr_mushroom
        push word 0
        call DrawSprite

.enemies:
        ; 2. Draw active enemies and shells
        mov si, enemies
        mov cx, MAX_ENEMIES

.loop:
        mov al, [si + EN_TYPE]
        cmp al, ENT_NONE
        je near .next

        mov ax, [si + EN_X]
        sub ax, [camera_x]          ; screen_x = world_x - camera_x
        cmp ax, -16
        jle near .next
        cmp ax, SCREEN_W
        jge near .next
        mov bx, ax                  ; BX = screen_x

        mov dx, [si + EN_Y]         ; DX = screen_y
        xor di, di                  ; DI = sprite flags

        cmp byte [si + EN_TYPE], ENT_KOOPA
        je .koopa

        ; Goomba (walk animation or flat)
        mov ax, spr_goomba
        cmp byte [si + EN_STATE], ENS_FLAT
        jne .goomba_walk
        mov ax, spr_goomba_flat
        jmp .draw
.goomba_walk:
        test byte [frame], 8        ; walking mirror toggle
        jz .draw
        mov di, F_MIRROR
        jmp .draw

.koopa:
        cmp byte [si + EN_STATE], ENS_SHELL
        jb .koopa_walk
        mov ax, spr_shell
        add dx, 2
        jmp .draw
.koopa_walk:
        mov ax, spr_koopa
        cmp byte [si + EN_DIR], 0
        je .draw
        mov di, F_MIRROR

.draw:
        push bx                     ; x
        push dx                     ; y
        push ax                     ; sprite addr
        push di                     ; flags
        call DrawSprite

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

        call DrawPopups
        ret

; ------------------------------------------------------------
; DrawMario
; Purpose : Draw Mario through camera_x with pose, facing, Super size,
;           and invulnerability blink.
; Inputs  : Reads mx_int, my_int, camera_x, mario_facing, hp,
;           invuln_timer, state, on_ground, mario_vx
; Outputs : None (draws into [drawseg])
; Regs    : None changed
; ------------------------------------------------------------
DrawMario:
        push ax
        push bx
        push cx

        mov bx, [mx_int]
        sub bx, [camera_x]          ; screen_x

        xor cx, cx                  ; flags
        cmp byte [mario_facing], 0
        je .chk_super
        or cx, F_MIRROR
.chk_super:
        cmp byte [hp], 2
        jb .chk_blink
        or cx, F_STRETCH
.chk_blink:
        cmp byte [invuln_timer], 0
        je .pick_pose
        or cx, F_BLINK

.pick_pose:
        mov ax, spr_mario_jump
        cmp byte [state], ST_DYING
        je .draw
        cmp byte [state], ST_WIN
        je .draw
        cmp byte [on_ground], 0
        je .draw

        mov ax, spr_mario_stand
        cmp word [mario_vx], 0
        je .draw
        test byte [mx_int], 8       ; walking animation toggle
        jz .draw
        mov ax, spr_mario_run

.draw:
        push bx                     ; screen_x
        push word [my_int]          ; screen_y (top-left)
        push ax                     ; sprite addr
        push cx                     ; flags
        call DrawSprite

        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; DrawBackdrop
; Purpose : Draw parallax clouds and bushes scrolling at half camera speed.
; Inputs  : Reads camera_x
; Outputs : Draws into [drawseg] behind level tiles
; Regs    : None changed
; ------------------------------------------------------------
DrawBackdrop:
        push ax
        push bx
        push cx

        mov bx, [camera_x]
        shr bx, 1                   ; half camera speed

        ; 3 clouds across parallax space (x = 40, 220, 400)
        mov cx, 3
        mov ax, 40
.cloud_loop:
        push ax
        sub ax, bx                  ; screen_x = cloud_x - (camera_x / 2)
        push ax
        push word 34
        push word 36
        push word 10
        push word COL_WHITE
        call FillRect
        add ax, 8
        push ax
        push word 26
        push word 20
        push word 8
        push word COL_WHITE
        call FillRect
        pop ax
        add ax, 180
        loop .cloud_loop

        ; 3 bushes across parallax space (x = 70, 250, 430, above row 10 ground)
        mov cx, 3
        mov ax, 70
.bush_loop:
        push ax
        sub ax, bx
        push ax
        push word 148
        push word 34
        push word 12
        push word COL_GREEN
        call FillRect
        add ax, 6
        push ax
        push word 142
        push word 22
        push word 6
        push word COL_LGREEN
        call FillRect
        pop ax
        add ax, 180
        loop .bush_loop

        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; DrawWorld
; Purpose : Clear frame buffer, draw parallax backdrop, map, entities,
;           Mario, HUD, and flip to VGA memory (Section 5.13 steps 9-10).
; Inputs  : Reads camera_x, fbseg
; Outputs : Increments frame, updates VGA memory
; Regs    : None changed
; ------------------------------------------------------------
DrawWorld:
        inc word [frame]

        mov ax, COL_SKY
        cmp byte [current_level], 2
        je .sky2
        cmp byte [current_level], 3
        je .sky3
        jmp .clr
.sky2:  mov ax, COL_BLUE            ; night sky for World 1-2
        jmp .clr
.sky3:  mov ax, COL_BLACK           ; underground/castle theme for World 1-3
.clr:
        push ax
        call ClearFrame

        cmp byte [current_level], 3
        je .skip_bg
        call DrawBackdrop
.skip_bg:

        push word [camera_x]
        call DrawMap

        call DrawEntities
        call DrawMario
        call DrawHUD

        cmp word [fbseg], 0
        je .no_flip
        call FlipFrame
.no_flip:
        ret
