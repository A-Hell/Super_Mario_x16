; items.inc - Module 12 (Phase 4): Blocks, coins, and mushroom power-up
; Procedures: CollectCoin, HandleHeadHitBlock, CheckCoinAt, CheckMapCoins,
;             SpawnMushroom, UpdateMushroom, CheckMushroomPickup

; ------------------------------------------------------------
; CollectCoin
; Purpose : Award +200 points and +1 coin; 100 coins = 0 + 1 life (max 99).
; Inputs  : None
; Outputs : Updates score, coins, lives
; Regs    : None changed
; ------------------------------------------------------------
CollectCoin:
        push word 200
        call AddScore
        push word 1200
        push word -350
        push word 3
        call PlaySound

        inc byte [coins]
        cmp byte [coins], 100
        jb .done
        mov byte [coins], 0
        cmp byte [lives], 99
        jae .done
        inc byte [lives]
.done:
        ret

; ------------------------------------------------------------
; HandleHeadHitBlock(px, py)
; Purpose : Trigger brick (2), coin ? block (3), or mushroom ? block (4)
;           when hit from below by Mario's head (Section 5.9).
; Inputs  : [bp+6]=px, [bp+4]=py
; Outputs : Updates level_work, score, coins, or spawns mushroom
; Regs    : None changed
; ------------------------------------------------------------
HandleHeadHitBlock:
        push bp
        mov bp, sp
        push ax
        push bx

        push word [bp+6]
        push word [bp+4]
        call GetTile                ; AX = tile code

        cmp ax, 2                   ; Brick?
        jne .check_coin_q
        cmp byte [hp], 2            ; only Super Mario breaks bricks
        jb near .done
        push word [bp+6]
        push word [bp+4]
        push word 0                 ; becomes sky
        call SetTile
        push word 50
        call AddScore
        push word [bp+6]
        push word [bp+4]
        push word 50
        call SpawnPopup
        push word 3800
        push word 300
        push word 3
        call PlaySound
        jmp .done

.check_coin_q:
        cmp ax, 3                   ; "?" block with coin?
        jne .check_mush_q
        push word [bp+6]
        push word [bp+4]
        push word 5                 ; becomes empty block
        call SetTile
        call CollectCoin

        ; Start pop-up coin animation above the bumped '?' block
        mov ax, [bp+6]
        and ax, 0FFF0h
        mov [pop_coin_x], ax
        mov ax, [bp+4]
        and ax, 0FFF0h
        sub ax, 16
        mov [pop_coin_y], ax
        mov byte [pop_coin_timer], 10
        jmp .done

.check_mush_q:
        cmp ax, 4                   ; "?" block with mushroom?
        jne .done
        push word [bp+6]
        push word [bp+4]
        push word 5                 ; becomes empty block
        call SetTile

        mov ax, [bp+6]
        and ax, 0FFF0h              ; block left x
        mov bx, [bp+4]
        and bx, 0FFF0h
        sub bx, 16                  ; spawn on top of block
        push ax
        push bx
        call SpawnMushroom

.done:
        pop bx
        pop ax
        pop bp
        ret 4

; ------------------------------------------------------------
; CheckCoinAt(px, py)
; Purpose : If tile at (px, py) is a coin (code 11), clear it and collect.
; Inputs  : [bp+6]=px, [bp+4]=py
; Outputs : Updates level_work, score, coins, lives
; Regs    : None changed
; ------------------------------------------------------------
CheckCoinAt:
        push bp
        mov bp, sp
        push ax

        push word [bp+6]
        push word [bp+4]
        call GetTile
        cmp ax, 11                  ; tile 11 = Coin
        jne .done

        push word [bp+6]
        push word [bp+4]
        push word 0                 ; becomes sky
        call SetTile
        call CollectCoin
        push word [bp+6]
        push word [bp+4]
        push word 200
        call SpawnPopup

.done:
        pop ax
        pop bp
        ret 4

; ------------------------------------------------------------
; CheckMapCoins
; Purpose : Check Mario's hitbox corners for map coins (tile 11).
; Inputs  : Reads mx_int, my_int, hp
; Outputs : Collects any overlapped coin tiles
; Regs    : None changed
; ------------------------------------------------------------
CheckMapCoins:
        push ax
        push bx
        push cx

        call GetMarioHeight
        mov cx, ax                  ; CX = 16 or 32

        ; Top-left corner (mx_int+2, my_int+2)
        mov ax, [mx_int]
        add ax, 2
        mov bx, [my_int]
        add bx, 2
        push ax
        push bx
        call CheckCoinAt

        ; Top-right corner (mx_int+13, my_int+2)
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call CheckCoinAt

        ; Bottom-left corner (mx_int+2, my_int+height-2)
        mov ax, [mx_int]
        add ax, 2
        mov bx, [my_int]
        add bx, cx
        sub bx, 2
        push ax
        push bx
        call CheckCoinAt

        ; Bottom-right corner (mx_int+13, my_int+height-2)
        mov ax, [mx_int]
        add ax, 13
        push ax
        push bx
        call CheckCoinAt

        pop cx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; SpawnMushroom(x, y)
; Purpose : Activate the mushroom at pixel position (x, y) moving right.
; Inputs  : [bp+6]=x (pixels), [bp+4]=y (pixels)
; Outputs : Sets mush_active = 1 and initializes mush_x/y/vx/vy
; Regs    : None changed
; ------------------------------------------------------------
SpawnMushroom:
        push bp
        mov bp, sp
        push ax

        mov byte [mush_active], 1
        mov ax, [bp+6]
        mov [mush_x], ax
        mov byte [mush_xfrac], 0
        mov ax, [bp+4]
        mov [mush_y], ax
        mov byte [mush_yfrac], 0
        mov word [mush_vx], MUSH_SPD
        mov word [mush_vy], 0

        pop ax
        pop bp
        ret 4

; ------------------------------------------------------------
; UpdateMushroom
; Purpose : Move active mushroom (1 px/frame, turns at walls, gravity),
;           and remove if it falls into a pit or leaves screen left.
; Inputs  : Reads/updates mush_* and camera_x
; Outputs : Updates mush_active, mush_x, mush_y, mush_vx, mush_vy
; Regs    : None changed
; ------------------------------------------------------------
UpdateMushroom:
        ; Animate block pop-up coin if active
        cmp byte [pop_coin_timer], 0
        je .chk_mush
        dec byte [pop_coin_timer]
        sub word [pop_coin_y], 2

.chk_mush:
        cmp byte [mush_active], 1
        jne near .ret

        push ax
        push bx

        ; 1. Horizontal move & wall bounce
        mov ax, [mush_vx]
        add [mush_xfrac], al
        mov al, ah
        cbw
        adc [mush_x], ax
        mov ax, [mush_x]            ; AX = mush x_int

        ; Remove if > 32 px left of camera
        mov bx, [camera_x]
        sub bx, 32
        cmp ax, bx
        jl near .kill

        cmp word [mush_vx], 0
        jl .chk_left

        ; Moving right: test right edge (x + 15)
        mov bx, [mush_y]
        add bx, 8                   ; mid-height
        mov ax, [mush_x]
        add ax, 15
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz .vert
        neg word [mush_vx]          ; turn around
        jmp .vert

.chk_left:
        mov bx, [mush_y]
        add bx, 8
        push word [mush_x]
        push bx
        call IsSolid
        test ax, ax
        jz .vert
        neg word [mush_vx]          ; turn around

.vert:
        ; 2. Gravity & floor collision
        mov ax, [mush_vy]
        add ax, GRAVITY
        push ax
        push word 0
        push word MAX_FALL
        call FP_Clamp
        mov [mush_vy], ax

        add [mush_yfrac], al
        mov al, ah
        cbw
        adc [mush_y], ax
        mov ax, [mush_y]            ; AX = mush y_int

        cmp ax, 192                 ; fell in pit?
        jge .kill

        mov bx, ax
        add bx, 15                  ; bottom pixel
        mov ax, [mush_x]
        add ax, 8                   ; centre x
        push ax
        push bx
        call IsSolid
        test ax, ax
        jz .done

        and bx, 0FFF0h
        sub bx, 16                  ; sit on top of tile
        mov [mush_y], bx
        mov byte [mush_yfrac], 0
        mov word [mush_vy], 0
        jmp .done

.kill:
        mov byte [mush_active], 0

.done:
        pop bx
        pop ax
.ret:
        ret

; ------------------------------------------------------------
; CheckMushroomPickup
; Purpose : Test Mario overlap with active mushroom. On pickup: +1000,
;           Small -> Super (hp = 2, feet fixed: y_top -= 16).
; Inputs  : Reads mush_*, mx_int, my_int, hp
; Outputs : Updates mush_active, score, hp, my_int, mario_y
; Regs    : None changed
; ------------------------------------------------------------
CheckMushroomPickup:
        cmp byte [mush_active], 1
        jne near .ret

        push ax
        push bx

        call GetMarioHeight
        mov bx, ax                  ; BX = Mario height (16 or 32)

        mov ax, [mx_int]
        add ax, 2
        push ax                     ; x1
        push word [my_int]          ; y1
        push word 12                ; w1
        push bx                     ; h1

        push word [mush_x]          ; x2
        push word [mush_y]          ; y2
        push word 16                ; w2
        push word 16                ; h2
        call RectOverlap
        test ax, ax
        jz .done

        mov byte [mush_active], 0
        push word 1000
        call AddScore
        push word [mx_int]
        push word [my_int]
        push word 1000
        call SpawnPopup
        push word 2400
        push word -240
        push word 6
        call PlaySound

        cmp byte [hp], 1
        jne .done                   ; already Super: points only
        mov byte [hp], 2
        sub word [my_int], 16       ; keep feet fixed (height 16 -> 32)
        mov ax, [my_int]
        shl ax, 8
        mov [mario_y], ax

.done:
        pop bx
        pop ax
.ret:
        ret
