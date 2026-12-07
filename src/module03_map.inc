; module03_map.inc - Tile drawing hooks (Noor)
; Procedures: DrawTile, DrawMap
; Data: tile_colour

; DrawTile(x, y, code) : a 16x16 square in the colour of the tile type
; Inputs: [bp+8]=x (may be negative) [bp+6]=y [bp+4]=code (0..12)
DrawTile:
        push bp
        mov bp, sp
        push ax
        push bx
        mov bx, [bp+4]
        mov al, [tile_colour+bx]
        xor ah, ah
        push word [bp+8]
        push word [bp+6]
        push word 16
        push word 16
        push ax
        call FillRect
        pop bx
        pop ax
        pop bp
        ret 6

; DrawMap(camera_x) : visible part of level_work, scrolling pixel by pixel
DrawMap:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        mov si, [bp+4]
        shr si, 4                   ; first column = camera_x / 16
        mov di, [bp+4]
        and di, 15
        neg di                      ; screen x of the first column
        mov cx, 21                  ; 20 columns + 1 partial
.col:
        cmp si, MAP_W
        jae near .done
        xor dx, dx                  ; row
.row:
        mov bx, dx
        shl bx, 6
        mov ax, dx
        shl ax, 2
        sub bx, ax
        add bx, si                  ; index = row*60 + column
        mov al, [level_work+bx]
        test al, al
        jz near .next
        xor ah, ah
        mov bx, dx
        shl bx, 4                   ; y = row*16
        push di                     ; x
        push bx                     ; y
        push ax                     ; tile code
        call DrawTile
.next:
        inc dx
        cmp dx, MAP_H
        jb near .row
        add di, 16
        inc si
        dec cx
        jnz near .col
.done:
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 2

; ---- map data ----
; colour of each tile code 0..12 (default VGA palette)
;              sky ground brick ? M empty pipes(4)  stair coin pole
tile_colour: db 0,  6,    4,   14,14, 8,  2,2,2,2,  7,    14,  10
