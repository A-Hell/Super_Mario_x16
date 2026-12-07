; module14_states.inc - Entity and Mario drawing hooks (Noor)
; Procedures: DrawEntities, DrawMario, DrawWorld

; ---- drawing the world ----
DrawEntities:
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        xor si, si
        mov di, ENT_MAX
.l:     mov al, [ents+si+E_TYPE]
        test al, al
        jz near .n
        mov bx, [ents+si+E_X]
        sub bx, [camera_x]
        cmp bx, -16
        jle near .n
        cmp bx, 320
        jge near .n
        mov dx, [ents+si+E_Y]
        sub dx, 16
        xor cx, cx
        cmp al, 3
        je near .mush
        cmp al, 2
        je near .koopa
        mov ax, spr_goomba
        cmp byte [ents+si+E_STATE], 2
        jne near .gw
        mov ax, spr_goomba_flat
        jmp near .draw
.gw:    test byte [frame], 8        ; walking animation
        jz near .draw
        mov cx, F_MIRROR
        jmp near .draw
.koopa: mov ax, spr_koopa
        cmp byte [ents+si+E_STATE], 3
        jb near .kw
        mov ax, spr_shell
        add dx, 2
        jmp near .draw
.kw:    cmp byte [ents+si+E_DIR], 0
        je near .draw
        mov cx, F_MIRROR
        jmp near .draw
.mush:  mov ax, spr_mushroom
.draw:  push bx
        push dx
        push ax
        push cx
        call DrawSprite
.n:     add si, ENT_SIZE
        dec di
        jnz near .l
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        ret

DrawMario:
        push ax
        push bx
        push cx
        push dx
        cmp byte [hide], 0
        jne near .o
        cmp word [invuln], 0
        je near .vis
        test word [frame], 2        ; blink: draw on alternate frames only
        jnz near .o
.vis:   call GetHeight
        mov dx, [my_int]
        sub dx, ax                  ; top y
        mov bx, [mx_int]
        sub bx, [camera_x]
        xor cx, cx
        cmp byte [facing], 0
        je near .nf
        or cx, F_MIRROR
.nf:    cmp byte [form], 0
        je near .ns
        or cx, F_STRETCH
.ns:    mov ax, spr_mario_jump
        cmp byte [state], ST_DYING
        je near .pose
        cmp byte [state], ST_WIN
        je near .pose
        cmp byte [on_ground], 0
        je near .pose
        mov ax, spr_mario_stand
        cmp word [vx], 0
        je near .pose
        test byte [mx_int], 8
        jz near .pose
        mov ax, spr_mario_run
.pose:  push bx
        push dx
        push ax
        push cx
        call DrawSprite
.o:     pop dx
        pop cx
        pop bx
        pop ax
        ret

DrawWorld:                          ; clear, draw, flip, then the HUD text
        push word COL_SKY
        call ClearFrame
        push word [camera_x]
        call DrawMap
        call DrawEntities
        call DrawMario
        call DrawHUD
        call FlipFrame
        call DrawHUDText
        ret
