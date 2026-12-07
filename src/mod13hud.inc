; mod13hud.inc - Module 13 (Phase 1 & 2): Font, text, decimal, and score
; Procedures: DrawChar, DrawText, DrawNumber, AddScore
; Data: font_8x8 (8x8 monochrome bitmap font, ASCII 32..90)

; ------------------------------------------------------------
; DrawChar(x, y, char, colour)
; Purpose : Draw one 8x8 character using font_8x8 (0 bits transparent).
; Inputs  : [bp+10]=x, [bp+8]=y, [bp+6]=char (ASCII), [bp+4]=colour
; Outputs : None (draws to [drawseg] via PutPixel)
; Regs    : None changed
; ------------------------------------------------------------
DrawChar:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si
        push di

        mov ax, [bp+6]              ; AL = ASCII character
        cmp al, 'a'
        jb .check_range
        cmp al, 'z'
        ja .check_range
        sub al, 20h                 ; fold lowercase 'a'..'z' to 'A'..'Z'

.check_range:
        cmp al, 32
        jb .use_space
        cmp al, 90
        jbe .lookup
.use_space:
        mov al, 32                  ; fallback to space for unsupported chars

.lookup:
        sub al, 32
        xor ah, ah
        shl ax, 3                   ; offset = (char - 32) * 8
        mov si, font_8x8
        add si, ax

        mov dx, [bp+8]              ; DX = current pixel y
        mov cx, 8                   ; 8 rows per character
.row:
        mov bl, [si]                ; BL = 8-bit row bitmap
        inc si
        push cx
        mov cx, 8                   ; 8 pixels per row
        mov di, [bp+10]             ; DI = current pixel x
.col:
        shl bl, 1                   ; MSB -> Carry
        jnc .skip
        push di                     ; x
        push dx                     ; y
        push word [bp+4]            ; colour
        call PutPixel
.skip:
        inc di
        loop .col

        pop cx
        inc dx                      ; next row
        loop .row

        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 8

; ------------------------------------------------------------
; DrawText(x, y, str_addr, colour)
; Purpose : Draw a null-terminated string horizontally (8 px per char).
; Inputs  : [bp+10]=x, [bp+8]=y, [bp+6]=str_addr, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawText:
        push bp
        mov bp, sp
        push ax
        push dx
        push si

        mov si, [bp+6]              ; SI = pointer to string
        mov dx, [bp+10]             ; DX = current x
.next:
        mov al, [si]
        test al, al                 ; end of string?
        jz .done
        xor ah, ah
        push dx                     ; x
        push word [bp+8]            ; y
        push ax                     ; char
        push word [bp+4]            ; colour
        call DrawChar
        add dx, 8                   ; advance 8 pixels to next character
        inc si
        jmp .next

.done:
        pop si
        pop dx
        pop ax
        pop bp
        ret 8

; ------------------------------------------------------------
; DrawNumber(x, y, value, min_digits, colour)
; Purpose : Convert unsigned 16-bit value to decimal via repeated
;           division by 10 (push remainders, pop in reverse) and draw.
; Inputs  : [bp+12]=x, [bp+10]=y, [bp+8]=value, [bp+6]=min_digits, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawNumber:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si

        mov ax, [bp+8]              ; AX = number to convert
        mov bx, 10                  ; divisor = 10
        xor cx, cx                  ; CX = digit count

.div_loop:
        xor dx, dx                  ; clear DX before 16-bit DIV
        div bx                      ; AX = quotient, DX = remainder (0..9)
        add dl, '0'                 ; convert remainder to ASCII
        push dx                     ; push digit onto stack
        inc cx
        test ax, ax                 ; more digits left?
        jnz .div_loop

.pad_loop:
        cmp cx, [bp+6]              ; pad with '0' up to min_digits
        jae .draw_loop
        push word '0'
        inc cx
        jmp .pad_loop

.draw_loop:
        mov si, [bp+12]             ; SI = current x
.pop_digit:
        pop ax                      ; pop digit in reverse (MSB first)
        push si                     ; x
        push word [bp+10]           ; y
        push ax                     ; ASCII digit
        push word [bp+4]            ; colour
        call DrawChar
        add si, 8                   ; advance 8 pixels
        loop .pop_digit

        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 10

; ------------------------------------------------------------
; AddScore(points)
; Purpose : Add 16-bit points to 32-bit score (score_hi:score_lo)
;           using ADD/ADC and clamp at 999,999 (000F:423Fh).
; Inputs  : [bp+4]=points (unsigned word)
; Outputs : Updates score_lo and score_hi in memory
; Regs    : None changed
; ------------------------------------------------------------
AddScore:
        push bp
        mov bp, sp
        push ax

        mov ax, [bp+4]              ; AX = points to add
        add [score_lo], ax
        adc word [score_hi], 0      ; propagate carry into high word

        cmp word [score_hi], MAX_SCORE_HI
        jb .done
        ja .clamp
        cmp word [score_lo], MAX_SCORE_LO
        jbe .done

.clamp:
        mov word [score_hi], MAX_SCORE_HI
        mov word [score_lo], MAX_SCORE_LO

.done:
        pop ax
        pop bp
        ret 2

; ------------------------------------------------------------
; 8x8 Bitmap Font Table (ASCII 32 ' ' through 90 'Z')
; Each character is 8 bytes (1 byte per row, MSB = leftmost pixel).
; ------------------------------------------------------------
font_8x8:
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 32 ' '
        db 18h,18h,18h,18h,18h,00h,18h,00h ; 33 '!'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 34 '"'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 35 '#'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 36 '$'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 37 '%'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 38 '&'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 39 '''
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 40 '('
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 41 ')'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 42 '*'
        db 00h,18h,18h,7Eh,18h,18h,00h,00h ; 43 '+'
        db 00h,00h,00h,00h,00h,18h,18h,30h ; 44 ','
        db 00h,00h,00h,7Eh,00h,00h,00h,00h ; 45 '-'
        db 00h,00h,00h,00h,00h,18h,18h,00h ; 46 '.'
        db 06h,0Ch,18h,30h,60h,40h,00h,00h ; 47 '/'
        db 3Ch,66h,6Eh,76h,66h,66h,3Ch,00h ; 48 '0'
        db 18h,38h,18h,18h,18h,18h,7Eh,00h ; 49 '1'
        db 3Ch,66h,06h,1Ch,30h,60h,7Eh,00h ; 50 '2'
        db 3Ch,66h,06h,1Ch,06h,66h,3Ch,00h ; 51 '3'
        db 0Ch,1Ch,3Ch,6Ch,7Eh,0Ch,0Ch,00h ; 52 '4'
        db 7Eh,60h,7Ch,06h,06h,66h,3Ch,00h ; 53 '5'
        db 3Ch,60h,60h,7Ch,66h,66h,3Ch,00h ; 54 '6'
        db 7Eh,06h,0Ch,18h,30h,30h,30h,00h ; 55 '7'
        db 3Ch,66h,66h,3Ch,66h,66h,3Ch,00h ; 56 '8'
        db 3Ch,66h,66h,3Eh,06h,06h,3Ch,00h ; 57 '9'
        db 00h,18h,18h,00h,18h,18h,00h,00h ; 58 ':'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 59 ';'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 60 '<'
        db 00h,00h,7Eh,00h,7Eh,00h,00h,00h ; 61 '='
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 62 '>'
        db 3Ch,66h,06h,1Ch,18h,00h,18h,00h ; 63 '?'
        db 00h,00h,00h,00h,00h,00h,00h,00h ; 64 '@'
        db 18h,3Ch,66h,66h,7Eh,66h,66h,00h ; 65 'A'
        db 7Ch,66h,66h,7Ch,66h,66h,7Ch,00h ; 66 'B'
        db 3Ch,66h,60h,60h,60h,66h,3Ch,00h ; 67 'C'
        db 78h,6Ch,66h,66h,66h,6Ch,78h,00h ; 68 'D'
        db 7Eh,60h,60h,7Ch,60h,60h,7Eh,00h ; 69 'E'
        db 7Eh,60h,60h,7Ch,60h,60h,60h,00h ; 70 'F'
        db 3Ch,66h,60h,6Eh,66h,66h,3Eh,00h ; 71 'G'
        db 66h,66h,66h,7Eh,66h,66h,66h,00h ; 72 'H'
        db 3Ch,18h,18h,18h,18h,18h,3Ch,00h ; 73 'I'
        db 0Eh,06h,06h,06h,66h,66h,3Ch,00h ; 74 'J'
        db 66h,6Ch,78h,70h,78h,6Ch,66h,00h ; 75 'K'
        db 60h,60h,60h,60h,60h,60h,7Eh,00h ; 76 'L'
        db 63h,77h,7Fh,6Bh,63h,63h,63h,00h ; 77 'M'
        db 66h,76h,7Eh,7Eh,6Eh,66h,66h,00h ; 78 'N'
        db 3Ch,66h,66h,66h,66h,66h,3Ch,00h ; 79 'O'
        db 7Ch,66h,66h,7Ch,60h,60h,60h,00h ; 80 'P'
        db 3Ch,66h,66h,66h,6Ah,6Ch,36h,00h ; 81 'Q'
        db 7Ch,66h,66h,7Ch,6Ch,66h,66h,00h ; 82 'R'
        db 3Ch,66h,60h,3Ch,06h,66h,3Ch,00h ; 83 'S'
        db 7Eh,18h,18h,18h,18h,18h,18h,00h ; 84 'T'
        db 66h,66h,66h,66h,66h,66h,3Ch,00h ; 85 'U'
        db 66h,66h,66h,66h,66h,3Ch,18h,00h ; 86 'V'
        db 63h,63h,63h,6Bh,7Fh,77h,63h,00h ; 87 'W'
        db 66h,66h,3Ch,18h,3Ch,66h,66h,00h ; 88 'X'
        db 66h,66h,66h,3Ch,18h,18h,18h,00h ; 89 'Y'
        db 7Eh,06h,0Ch,18h,30h,60h,7Eh,00h ; 90 'Z'
