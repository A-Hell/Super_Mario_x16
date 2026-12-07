; mod02vid.inc - Module 2: video mode and drawing primitives
; Procedures: SetMode13h, RestoreTextMode, PutPixel, FillRect

; SetMode13h : switch to VGA Mode 13h (320x200, 256 colours)
SetMode13h:
        push ax
        mov ax, 0013h
        int 10h
        pop ax
        ret

; RestoreTextMode : switch back to 80x25 text mode (03h)
RestoreTextMode:
        push ax
        mov ax, 0003h
        int 10h
        pop ax
        ret

; PutPixel(x, y, colour)  Inputs: [bp+8]=x [bp+6]=y [bp+4]=colour (clipped)
PutPixel:
        push bp
        mov bp, sp
        push ax
        push di
        push es
        cmp word [bp+8], SCREEN_W
        jae near .out
        cmp word [bp+6], SCREEN_H
        jae near .out
        mov ax, [drawseg]
        mov es, ax
        mov di, [bp+6]
        mov ax, di
        shl di, 8
        shl ax, 6
        add di, ax                  ; y*320
        add di, [bp+8]              ; + x
        mov al, [bp+4]
        mov [es:di], al
.out:
        pop es
        pop di
        pop ax
        pop bp
        ret 6

; FillRect(x, y, w, h, colour)  Inputs: [bp+12]=x [bp+10]=y [bp+8]=w [bp+6]=h [bp+4]=colour
; Clipped on all four sides. Changes: none
FillRect:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        push es
        mov ax, [drawseg]
        mov es, ax
        mov bx, [bp+12]             ; x
        mov cx, [bp+8]              ; w
        mov si, [bp+10]             ; y
        mov dx, [bp+6]              ; h
        test bx, bx                 ; clip left
        jns near .x1
        add cx, bx
        xor bx, bx
.x1:    mov ax, bx                  ; clip right
        add ax, cx
        cmp ax, SCREEN_W
        jle near .x2
        mov cx, SCREEN_W
        sub cx, bx
.x2:    cmp cx, 0
        jle near .done
        test si, si                 ; clip top
        jns near .y1
        add dx, si
        xor si, si
.y1:    mov ax, si                  ; clip bottom
        add ax, dx
        cmp ax, SCREEN_H
        jle near .y2
        mov dx, SCREEN_H
        sub dx, si
.y2:    cmp dx, 0
        jle near .done
        mov di, si
        shl di, 8
        shl si, 6
        add di, si
        add di, bx                  ; DI = y*320 + x
        mov al, [bp+4]
        cld
.row:
        push di
        push cx
        rep stosb                   ; one row of pixels
        pop cx
        pop di
        add di, SCREEN_W            ; next row
        dec dx
        jnz near .row
.done:
        pop es
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 10
