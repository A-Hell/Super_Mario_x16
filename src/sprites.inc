; module04_sprites.inc - Module 4: sprites
; Procedures: InitSprites, DrawSpriteRow, DrawSprite
; Data: spr_chars, spr_cols and the sprite art (ASCII, converted by InitSprites)

; InitSprites : ASCII art -> palette indices IN PLACE. Call once.
InitSprites:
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
        mov si, spr_start
        mov dx, spr_end - spr_start
.n:
        lodsb
        mov di, spr_chars
        mov cx, SPR_NCHARS
        repne scasb
        jne near .t
        mov ax, SPR_NCHARS-1
        sub ax, cx
        mov bx, ax
        mov al, [spr_cols+bx]
        jmp near .st
.t:     xor al, al
.st:    mov [si-1], al
        dec dx
        jnz near .n
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        ret

; DrawSpriteRow(x, y, rowptr, flags) : one 16-pixel row, clipped per pixel
; Inputs : [bp+10]=x [bp+8]=y [bp+6]=pointer to 16 bytes [bp+4]=flags
DrawSpriteRow:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        push es
        mov ax, [bp+8]
        cmp ax, SCREEN_H            ; unsigned: also rejects negative y
        jae near .out
        mov dx, ax
        shl ax, 8
        shl dx, 6
        add ax, dx
        mov [rowoff], ax            ; rowoff = y*320
        mov ax, [drawseg]
        mov es, ax
        mov si, [bp+6]
        xor cx, cx                  ; column 0..15
.col:
        mov dx, cx
        test word [bp+4], F_MIRROR
        jz near .nm
        mov dx, 15
        sub dx, cx                  ; mirrored: read the row backwards
.nm:    mov bx, si
        add bx, dx
        mov al, [bx]
        test al, al                 ; 0 = transparent
        jz near .skip
        mov di, [bp+10]
        add di, cx
        cmp di, SCREEN_W            ; unsigned: rejects off-screen left/right
        jae near .skip
        add di, [rowoff]
        mov [es:di], al
.skip:  inc cx
        cmp cx, 16
        jb near .col
.out:
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 8

; DrawSprite(x, y, addr, flags)  F_MIRROR, F_STRETCH (16x32), F_BLINK. Clipped.
DrawSprite:
        push bp
        mov bp, sp
        push ax
        push cx
        push dx
        push si
        test word [bp+4], F_BLINK   ; blink: draw on alternate frames only
        jz near .start
        test word [frame], 2
        jnz near .done
.start:
        ; Fast direct path when flags == 0 and sprite is fully inside 320x200
        cmp word [bp+4], 0
        jne near .slow
        cmp word [bp+10], SCREEN_W - 16
        ja near .slow
        cmp word [bp+8], SCREEN_H - 16
        ja near .slow

        push di
        push es
        mov ax, [drawseg]
        mov es, ax
        mov di, [bp+8]
        mov ax, di
        shl di, 8
        shl ax, 6
        add di, ax                  ; DI = y * 320
        add di, [bp+10]             ; + x
        mov si, [bp+6]
        cld
        mov dx, 16
.frow:
        mov cx, 16
.fcol:
        lodsb
        test al, al
        jz .fskip
        mov [es:di], al
.fskip:
        inc di
        loop .fcol
        add di, 304                 ; next row (320 - 16)
        dec dx
        jnz .frow
        pop es
        pop di
        jmp near .done

.slow:
        mov si, [bp+6]
        mov dx, [bp+8]
        mov cx, 16
.row:
        push word [bp+10]
        push dx
        push si
        push word [bp+4]
        call DrawSpriteRow
        test word [bp+4], F_STRETCH
        jz near .one
        inc dx
        push word [bp+10]
        push dx
        push si
        push word [bp+4]
        call DrawSpriteRow
.one:   inc dx
        add si, 16
        dec cx
        jnz near .row
.done:  pop si
        pop dx
        pop cx
        pop ax
        pop bp
        ret 8

; ---- sprite & tile data ----
spr_chars:  db '.KRBSNYWGLDA'
spr_cols:   db 0, COL_BLACK, COL_RED, COL_BLUE, 12, COL_BROWN, COL_YELLOW, COL_WHITE, COL_GREEN, COL_LGREEN, COL_DGRAY, COL_LGRAY

spr_start:
spr_mario_stand:
        db '....RRRRR.......'
        db '...RRRRRRRRR....'
        db '...NNNSSNS......'
        db '..NSNSSSNSSS....'
        db '..NSNNSSSNSSS...'
        db '..NNSSSSNNNN....'
        db '....SSSSSSS.....'
        db '...RRBRRRR......'
        db '..RRRBRRBRRR....'
        db '.RRRRBBBBRRRR...'
        db '.SSRBYBBYBRSS...'
        db '.SSSBBBBBBSSS...'
        db '.SSBBBBBBBBSS...'
        db '...BBB..BBB.....'
        db '..NNN....NNN....'
        db '.NNNN....NNNN...'
spr_mario_run:
        db '....RRRRR.......'
        db '...RRRRRRRRR....'
        db '...NNNSSNS......'
        db '..NSNSSSNSSS....'
        db '..NSNNSSSNSSS...'
        db '..NNSSSSNNNN....'
        db '....SSSSSSS.....'
        db '...RRBRRRR......'
        db '..RRRBRRBRRR....'
        db '.RRRRBBBBRRRR...'
        db '.SSRBYBBYBRSS...'
        db '.SSSBBBBBBSSS...'
        db '.SSBBBBBBBBSS...'
        db '..BBBB...BBB....'
        db '.NNNN.....NNN...'
        db 'NNNN........NNN.'
spr_mario_jump:
        db '....RRRRR.......'
        db '...RRRRRRRRR....'
        db '...NNNSSNS......'
        db '..NSNSSSNSSS....'
        db '..NSNNSSSNSSS...'
        db '..NNSSSSNNNN....'
        db '....SSSSSSS.....'
        db '...RRBRRRR..SS..'
        db '..RRRBRRBRRRSS..'
        db '.RRRRBBBBRRRR...'
        db '.SSRBYBBYBRSS...'
        db '..SSBBBBBBSS....'
        db '...BBBBBBBBBB...'
        db '..BBBB....BBBNN.'
        db '.NNN........NNN.'
        db '.NN..........NN.'
spr_goomba:
        db '......KKKK......'
        db '....KNNNNNNK....'
        db '...KNNNNNNNNK...'
        db '..KNNNNNNNNNNK..'
        db '..KNWWNNNNWWNK..'
        db '.KNWKWNNNNWKWNK.'
        db '.KNNKKNNNNKKNNK.'
        db '.KNNNNNNNNNNNNK.'
        db '..KNNNNNNNNNNK..'
        db '...KKYYYYYYKK...'
        db '...KYYYYYYYYK...'
        db '...KYYYYYYYYK...'
        db '..KKKYYYYYYKKK..'
        db '.KKKKKYYYYKKKKK.'
        db '.KKKK......KKKK.'
        db '..KK........KK..'
spr_goomba_flat:
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '....KKKKKKKK....'
        db '..KKNNNNNNNNKK..'
        db '.KNNWKNNNNKWNNK.'
        db '.KNNNNNNNNNNNNK.'
        db '.KKYYYYYYYYYYKK.'
        db '..KKKKKKKKKKKK..'
spr_koopa:
        db '......GGG.......'
        db '.....GGGGG......'
        db '.....GWKGG......'
        db '.....GGGGG......'
        db '......YYY.......'
        db '.....YYYYY......'
        db '....GGGGGGG.....'
        db '...GGWWGGWWG....'
        db '..GGWWWGGWWWG...'
        db '..GGGGGGGGGGG...'
        db '..GGWWGGGWWGG...'
        db '...GGGGGGGGG....'
        db '....YYY.YYY.....'
        db '...YYYY.YYYY....'
        db '...KKK...KKK....'
        db '..KKKK...KKKK...'
spr_shell:
        db '................'
        db '................'
        db '................'
        db '................'
        db '................'
        db '....GGGGGGGG....'
        db '...GGWWGGWWGG...'
        db '..GGWWWGGWWWGG..'
        db '..GGGGGGGGGGGG..'
        db '..GGWWGGGGWWGG..'
        db '..GGGGGGGGGGGG..'
        db '..KGGGGGGGGGGK..'
        db '..KYYYYYYYYYYK..'
        db '...KKKKKKKKKK...'
        db '................'
        db '................'
spr_mushroom:
        db '................'
        db '................'
        db '................'
        db '................'
        db '.....RRRRRR.....'
        db '...RRRRWWRRRR...'
        db '..RWWWRRRRWWWR..'
        db '.RRWWWWRRRRWWWR.'
        db 'RRRWWWRRRRRRWWRR'
        db 'RRRRRRRRRRRRRRRR'
        db '.KKKWWWWWWWWKKK.'
        db '..KWWKWWWWKWWK..'
        db '..KWWKWWWWKWWK..'
        db '..KWWWWWWWWWWK..'
        db '...KWWWWWWWWK...'
        db '....KKKKKKKK....'
spr_coin:
        db '................'
        db '................'
        db '......KKKK......'
        db '....KKYYYYKK....'
        db '...KYYYYYYYYK...'
        db '..KYYYYNYYYYYK..'
        db '..KYYYYNYYYYYK..'
        db '..KYYYYNYYYYYK..'
        db '..KYYYYNYYYYYK..'
        db '..KYYYYNYYYYYK..'
        db '..KYYYYNYYYYYK..'
        db '...KYYYYYYYYK...'
        db '....KKYYYYKK....'
        db '......KKKK......'
        db '................'
        db '................'
spr_flag:
        db '................'
        db '.............WW.'
        db '...........GGGG.'
        db '.........GGGGGG.'
        db '.......GGGGWGGG.'
        db '.....GGGGWWGGGG.'
        db '...GGGGGGGGGGGG.'
        db '.GGGGGGGGGGGGGG.'
        db '...GGGGGGGGGGGG.'
        db '.....GGGGGGGGGG.'
        db '.......GGGGGGGG.'
        db '.........GGGGGG.'
        db '...........GGGG.'
        db '.............GG.'
        db '................'
        db '................'
spr_coin_spin:
        db '................'
        db '................'
        db '.......KK.......'
        db '......KYYK......'
        db '......KYYK......'
        db '......KNYK......'
        db '......KNYK......'
        db '......KNYK......'
        db '......KNYK......'
        db '......KNYK......'
        db '......KNYK......'
        db '......KYYK......'
        db '......KYYK......'
        db '.......KK.......'
        db '................'
        db '................'
tile_ground:
        db 'LLLLLLLLLLLLLLLL'
        db 'LLGLLLGLLLGLLLGL'
        db 'GGGGGGGGGGGGGGGG'
        db 'KGGKGGKGGKGGKGGK'
        db 'NNKNNNNNNKNNNNNN'
        db 'NNNNNSNNNNNNNSNN'
        db 'NNSNNNNNNNNKNNNN'
        db 'NNNNNDNNNNNNNNNN'
        db 'NKNNNNNNNSNNNNKN'
        db 'NNNNNNNNNNNNNNNN'
        db 'NNNSNNNNNNNNKNNN'
        db 'NNNNNNKNNNNNNNNN'
        db 'NNNNNNNNNDNNNNNN'
        db 'NKNNNNNNNNNNNSNN'
        db 'NNNNNSNNNNNNNNNN'
        db 'NNNNNNNNKNNNNNNN'
tile_brick:
        db 'SSSSSSSSSSSSSSSS'
        db 'RRRRRRRKRRRRRRRK'
        db 'RRRRRRRKRRRRRRRK'
        db 'KKKKKKKKKKKKKKKK'
        db 'SSSKSSSSSSSSSSSK'
        db 'RRRKRRRRRRRRRRRK'
        db 'RRRKRRRRRRRRRRRK'
        db 'KKKKKKKKKKKKKKKK'
        db 'SSSSSSSSSSSSSSSS'
        db 'RRRRRRRKRRRRRRRK'
        db 'RRRRRRRKRRRRRRRK'
        db 'KKKKKKKKKKKKKKKK'
        db 'SSSKSSSSSSSSSSSK'
        db 'RRRKRRRRRRRRRRRK'
        db 'RRRKRRRRRRRRRRRK'
        db 'KKKKKKKKKKKKKKKK'
tile_qblock:
        db 'KKKKKKKKKKKKKKKK'
        db 'KYYYYYYYYYYYYYYK'
        db 'KYKYYYYYYYYYYKYK'
        db 'KYYYYKKKKKKYYYYK'
        db 'KYYYKKWWWWKKYYYK'
        db 'KYYYKKWNWWKKYYYK'
        db 'KYYYYYNNWWKKYYYK'
        db 'KYYYYYYWWKKYYYYK'
        db 'KYYYYYYWWKYYYYYK'
        db 'KYYYYYYNNYYYYYYK'
        db 'KYYYYYYWWYYYYYYK'
        db 'KYYYYYYWWYYYYYYK'
        db 'KYYYYYYNNYYYYYYK'
        db 'KYKYYYYYYYYYYKYK'
        db 'KYYYYYYYYYYYYYYK'
        db 'KKKKKKKKKKKKKKKK'
tile_empty:
        db 'KKKKKKKKKKKKKKKK'
        db 'KAAAAAAAAAAAAAAK'
        db 'KAKDDDDDDDDDDKDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KADDDDDDDDDDDDDK'
        db 'KAKDDDDDDDDDDKDK'
        db 'KDDDDDDDDDDDDDDK'
        db 'KKKKKKKKKKKKKKKK'
tile_pipe_tl:
        db 'KKKKKKKKKKKKKKKK'
        db 'KLLLLLLLLLLLLLLL'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGLLGGGLLLGGGGGG'
        db 'KGGGGGGGGGGGGGGG'
        db 'KKKKKKKKKKKKKKKK'
        db '..KGGLLGGGLLLGGG'
tile_pipe_tr:
        db 'KKKKKKKKKKKKKKKK'
        db 'LLLLLLLLLLLLLLGK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGGGDK'
        db 'GGGGGGGGGGGGDDDK'
        db 'KKKKKKKKKKKKKKKK'
        db 'GGGGGGGGGGGGDK..'
tile_pipe_bl:
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
        db '..KGGLLGGGLLLGGG'
tile_pipe_br:
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
        db 'GGGGGGGGGGGGDK..'
tile_stair:
        db 'WWWWWWWWWWWWWWWK'
        db 'WAAAAAAAAAAAAADK'
        db 'WAKKKKKKKKKKKKDK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKAAAAAAAAAADAK'
        db 'WAKDDDDDDDDDDDAK'
        db 'WDDDDDDDDDDDDDDK'
        db 'KKKKKKKKKKKKKKKK'
tile_pole:
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
tile_pole_top:
        db '.....KYYYYK.....'
        db '....KYYWWYYK....'
        db '....KYYYYYYK....'
        db '....KYYYYDDK....'
        db '.....KYYYYK.....'
        db '......KKKK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
        db '......KWWK......'
spr_end:
