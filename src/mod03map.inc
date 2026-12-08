; mod03map.inc - Module 3: level map and tile drawing
; Procedures: InitMap, ResetMap, GetTile, SetTile, IsSolid, DrawTile, DrawMap
; Data: charset, tile_colour, map_src (the level as text)

; InitMap : ASCII map_src -> tile codes in level_orig
InitMap:
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        push es
        push ds
        pop es
        cld
        mov si, map_src
        cmp byte [current_level], 2
        je .lvl2
        cmp byte [current_level], 3
        je .lvl3
        jmp .start_map
.lvl2:  mov si, map_src_2
        jmp .start_map
.lvl3:  mov si, map_src_3
.start_map:
        mov bx, level_orig
        mov dx, MAP_SIZE
.next:
        lodsb
        mov di, charset
        mov cx, CHARSET_LEN
        repne scasb
        jne near .sky
        mov ax, CHARSET_LEN-1       ; code = position in charset
        sub ax, cx
        jmp near .store
.sky:   xor ax, ax
.store: mov [bx], al
        inc bx
        dec dx
        jnz near .next
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        ret

; ResetMap : level_work = level_orig (one block move)
ResetMap:
        push cx
        push si
        push di
        push es
        push ds
        pop es
        mov si, level_orig
        mov di, level_work
        mov cx, MAP_SIZE
        cld
        rep movsb
        pop es
        pop di
        pop si
        pop cx
        ret

; GetTile(px, py) -> AX = tile code.  Out of range left/right = solid, above/below = sky
GetTile:
        push bp
        mov bp, sp
        push bx
        push cx
        mov ax, [bp+6]
        shr ax, 4                   ; column
        cmp ax, MAP_W
        jae near .wall
        mov bx, [bp+4]
        shr bx, 4                   ; row
        cmp bx, MAP_H
        jae near .sky
        mov cx, bx
        shl bx, 6
        shl cx, 2
        sub bx, cx                  ; row*60
        add bx, ax
        mov al, [level_work+bx]
        xor ah, ah
        jmp near .out
.wall:  mov ax, 1
        jmp near .out
.sky:   xor ax, ax
.out:   pop cx
        pop bx
        pop bp
        ret 4

; SetTile(px, py, code) : write a tile of the working map
SetTile:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        mov ax, [bp+8]
        shr ax, 4
        cmp ax, MAP_W
        jae near .o
        mov bx, [bp+6]
        shr bx, 4
        cmp bx, MAP_H
        jae near .o
        mov cx, bx
        shl bx, 6
        shl cx, 2
        sub bx, cx
        add bx, ax
        mov al, [bp+4]
        mov [level_work+bx], al
.o:     pop cx
        pop bx
        pop ax
        pop bp
        ret 6

; IsSolid(px, py) -> AX = 1 if the tile is solid (codes 1..10)
IsSolid:
        push bp
        mov bp, sp
        push word [bp+6]
        push word [bp+4]
        call GetTile
        cmp ax, 1
        jb near .no
        cmp ax, 10
        ja near .no
        mov ax, 1
        jmp near .o
.no:    xor ax, ax
.o:     pop bp
        ret 4

; DrawFastTile(x, y, spr_addr) : fast rep movsw copy for unclipped opaque 16x16 tiles
; Inputs: [bp+8]=x (0..304) [bp+6]=y (0..184) [bp+4]=16x16 bitmap address
DrawFastTile:
        push bp
        mov bp, sp
        push ax
        push cx
        push dx
        push si
        push di
        push es
        mov ax, [drawseg]
        mov es, ax
        mov di, [bp+6]
        mov ax, di
        shl di, 8
        shl ax, 6
        add di, ax                  ; y * 320
        add di, [bp+8]              ; + x
        mov si, [bp+4]
        cld
        mov dx, 16
.row:
        mov cx, 8                   ; 8 words = 16 pixels
        rep movsw
        add di, 304                 ; next row (320 - 16)
        dec dx
        jnz .row
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop ax
        pop bp
        ret 6

; DrawTile(x, y, code) : textured 16x16 tile sprite for codes 1..12
; Inputs: [bp+8]=x (may be negative) [bp+6]=y [bp+4]=code (0..12)
DrawTile:
        push bp
        mov bp, sp
        push ax
        push bx
        mov bx, [bp+4]
        cmp bx, 1
        jb near .done
        cmp bx, 12
        ja near .done
        cmp bx, 11                  ; tile 11 = spinning Coin sprite
        je .draw_coin
        cmp bx, 12                  ; tile 12 = Flag pole (top finial at y=32)
        jne .lookup
        cmp word [bp+6], 32
        jne .lookup
        mov ax, tile_pole_top
        jmp .draw_spr
.lookup:
        shl bx, 1
        mov ax, [tile_spr_table + bx]
        ; Fast path for unclipped opaque tiles (1..5 and 10)
        cmp word [bp+4], 5
        jbe .chk_bounds
        cmp word [bp+4], 10
        jne .draw_spr
.chk_bounds:
        cmp word [bp+8], 0
        jl .draw_spr
        cmp word [bp+8], SCREEN_W - 16
        jg .draw_spr
        cmp word [bp+6], 0
        jl .draw_spr
        cmp word [bp+6], SCREEN_H - 16
        jg .draw_spr
        push word [bp+8]
        push word [bp+6]
        push ax
        call DrawFastTile
        jmp .done
.draw_coin:
        mov ax, spr_coin
        test byte [frame], 4
        jz .draw_spr
        mov ax, spr_coin_spin
.draw_spr:
        push word [bp+8]
        push word [bp+6]
        push ax
        push word 0
        call DrawSprite
.done:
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
        mov dx, 1                   ; start at row 1 (row 0 is HUD strip)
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
; sprite pointer for each tile code 0..12
tile_spr_table:
        dw 0                        ; 0: sky
        dw tile_ground              ; 1: ground
        dw tile_brick               ; 2: brick
        dw tile_qblock              ; 3: ? block (coin)
        dw tile_qblock              ; 4: ? block (mushroom)
        dw tile_empty               ; 5: empty block
        dw tile_pipe_tl             ; 6: pipe top-left
        dw tile_pipe_tr             ; 7: pipe top-right
        dw tile_pipe_bl             ; 8: pipe body-left
        dw tile_pipe_br             ; 9: pipe body-right
        dw tile_stair               ; 10: stair block
        dw spr_coin                 ; 11: coin (animated above)
        dw tile_pole                ; 12: flag pole
charset:    db '.GB?ME[]()Sc|'      ; index = tile code 0..12

; ---- level map as text (60 x 12). Legend:
; . sky  G ground  B brick  ? coin block  M mushroom block  E empty
; [ ] pipe top   ( ) pipe body   S stair/solid   c coin   | flag pole
; Each row below adds up to exactly 60 characters.
map_src:
        db '..........','..........','..........','..........','..........','..........'     ; 0  HUD row
        db '..........','..........','..........','..........','..........','..........'     ; 1
        db '..........','..........','..........','..........','..........','.......','|','..' ; 2  pole top
        db '..........','..........','..........','..........','..........','.......','|','..' ; 3
        db '..........','..........','..........','..........','..........','.......','|','..' ; 4
        db '..........','..........','..........','..........','..........','.......','|','..' ; 5
        db '........','M','...','BBB','?','............','?','....','BBB','..........','M','?','.....','S','...|..'   ; 6
        db '..........','..........','..','ccc','..........','.','[]','..','ccc','.........','SS','...|..'            ; 7
        db '..........','........','ccc','.........','[]','....','()','.......','c','.....','SSS','...|..'            ; 8
        db '..........','..........','..........','()','....','()','..........','..','SSSS','...','S','..'             ; 9  Mario stands here
        db 'GGGGGGGGGG','GGGGGGGGGG','GG','...','GGGGGGGGGG','GGGGG','...','GGGGGGGGGG','GGGGGGG'                       ; 10 ground, pits
        db 'GGGGGGGGGG','GGGGGGGGGG','GG','...','GGGGGGGGGG','GGGGG','...','GGGGGGGGGG','GGGGGGG'                       ; 11
        times MAP_SIZE-($-map_src) db 0         ; build error unless exactly 12 rows of 60
        times ($-map_src)-MAP_SIZE db 0

; ---- World 1-2 map as text (60 x 12) ----
map_src_2:
        db '..........','..........','..........','..........','..........','..........'     ; 0  HUD row
        db '..........','..........','..........','..........','..........','..........'     ; 1
        db '..........','..........','..........','..........','..........','.......','|','..' ; 2  pole top
        db '..........','..........','..........','..........','..........','.......','|','..' ; 3
        db '..........','.....BBB..','......?...','..........','..........','.......','|','..' ; 4
        db '..........','..........','..........','..........','..........','.......','|','..' ; 5
        db '.....?BBM?','.......ccc','c.........','..BBB?B...','..........','...S','...|..'     ; 6
        db '..........','..........','...[].....','.........M','?.........','..SS','...|..'     ; 7
        db '..........','..[].ccc..','...()....c','cc........','....[]....','.SSS','...|..'     ; 8
        db '..........','..()......','...().....','..........','....()....','SSSS','...S..'     ; 9
        db 'GGGGGGGGGG','GGGGG','...','GGGGGGGGGG','G','...','GGGGGGGGGG','GGGGGGGGGG','GGGGGGGG' ; 10 ground, pits
        db 'GGGGGGGGGG','GGGGG','...','GGGGGGGGGG','G','...','GGGGGGGGGG','GGGGGGGGGG','GGGGGGGG' ; 11
        times MAP_SIZE-($-map_src_2) db 0       ; build error unless exactly 12 rows of 60
        times ($-map_src_2)-MAP_SIZE db 0

; ---- World 1-3 map as text (60 x 12, underground/castle) ----
map_src_3:
        db '..........','..........','..........','..........','..........','..........'     ; 0  HUD row
        db '..........','..........','..........','..........','..........','..........'     ; 1
        db '..........','..........','..........','..........','..........','.......','|','..' ; 2  pole top
        db '..........','..........','..........','..........','..........','.......','|','..' ; 3
        db '..........','..........','BBB?B.....','..........','..........','.......','|','..' ; 4
        db '..........','M?........','..........','......?...','..........','.......','|','..' ; 5
        db '.....BBB..','..........','...cccc...','..........','BBB?M.....','...S','...|..'     ; 6
        db '..........','..........','......[]..','..........','..........','..SS','...|..'     ; 7
        db '..........','...[]..ccc','......()..','....ccc...','.......[].','.SSS','...|..'     ; 8
        db '..........','...().....','......()..','..........','.......().','SSSS','...S..'     ; 9
        db 'GGGGGGGGGG','GGGGGGG...','GGGGGGGGGG','GGGG...GGG','GGGGGGGGGG','GGGGGGGGGG'       ; 10 ground, pits
        db 'GGGGGGGGGG','GGGGGGG...','GGGGGGGGGG','GGGG...GGG','GGGGGGGGGG','GGGGGGGGGG'       ; 11
        times MAP_SIZE-($-map_src_3) db 0       ; build error unless exactly 12 rows of 60
        times ($-map_src_3)-MAP_SIZE db 0
