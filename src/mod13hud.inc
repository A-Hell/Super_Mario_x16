; mod13hud.inc - Module 13: Font, decimal, score, HUD, hurry blink & pop-ups
; Procedures: DrawChar, DrawText, DrawNumber, AddScore, DrawScoreVal,
;             DrawScore, DrawHeart, DrawHUD, ScoreFlagPole,
;             SpawnPopup, UpdatePopups, DrawPopups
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

        ; Fast direct write when character is fully on screen (0..312, 0..192)
        cmp word [bp+10], SCREEN_W - 8
        ja .slow
        cmp word [bp+8], SCREEN_H - 8
        ja .slow

        push es
        mov ax, [drawseg]
        mov es, ax
        mov di, [bp+8]
        mov ax, di
        shl di, 8
        shl ax, 6
        add di, ax                  ; DI = y * 320
        add di, [bp+10]             ; + x
        mov al, [bp+4]              ; AL = colour
        mov dx, 8
.frow:
        mov bl, [si]
        inc si
        mov cx, 8
.fcol:
        shl bl, 1
        jnc .fskip
        mov [es:di], al
.fskip:
        inc di
        loop .fcol
        add di, 312                 ; next row (320 - 8)
        dec dx
        jnz .frow
        pop es
        jmp .done_char

.slow:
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

.done_char:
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
; DrawScoreVal(x, y, hi_word, lo_word, colour)
; Purpose : Draw any 32-bit score (hi_word:lo_word) as 6 zero-padded digits
;           using two-step 16-bit DIV 10 and stack push/pop.
; Inputs  : [bp+12]=x, [bp+10]=y, [bp+8]=hi, [bp+6]=lo, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawScoreVal:
        push bp
        mov bp, sp
        push ax
        push bx
        push cx
        push dx
        push si
        push di

        mov si, [bp+8]              ; SI = high word
        mov di, [bp+6]              ; DI = low word
        mov bx, 10                  ; divisor = 10
        xor cx, cx                  ; CX = digit count

.div_loop:
        xor dx, dx
        mov ax, si                  ; divide high word by 10
        div bx
        mov si, ax                  ; new high word
        mov ax, di                  ; divide (remainder_hi : low word) by 10
        div bx
        mov di, ax                  ; new low word
        add dl, '0'                 ; remainder (0..9) -> ASCII
        push dx
        inc cx
        mov ax, si
        or ax, di
        jnz .div_loop

.pad_loop:
        cmp cx, 6                   ; pad to 6 digits
        jae .draw_loop
        push word '0'
        inc cx
        jmp .pad_loop

.draw_loop:
        mov si, [bp+12]             ; SI = current x
.pop_digit:
        pop ax
        push si                     ; x
        push word [bp+10]           ; y
        push ax                     ; ASCII digit
        push word [bp+4]            ; colour
        call DrawChar
        add si, 8
        loop .pop_digit

        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        pop bp
        ret 10

; ------------------------------------------------------------
; DrawScore(x, y, colour)
; Purpose : Draw current 32-bit score (score_hi:score_lo).
; Inputs  : [bp+8]=x, [bp+6]=y, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawScore:
        push bp
        mov bp, sp
        push word [bp+8]
        push word [bp+6]
        push word [score_hi]
        push word [score_lo]
        push word [bp+4]
        call DrawScoreVal
        pop bp
        ret 6

; ------------------------------------------------------------
; DrawHeart(x, y, colour)
; Purpose : Draw an 8x8 heart icon at (x, y) in the given colour.
; Inputs  : [bp+8]=x, [bp+6]=y, [bp+4]=colour
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawHeart:
        push bp
        mov bp, sp
        push bx
        push cx
        push dx
        push si
        push di

        mov si, heart_bmp
        mov dx, [bp+6]              ; DX = current y
        mov cx, 8
.row:
        mov bl, [si]
        inc si
        push cx
        mov cx, 8
        mov di, [bp+8]              ; DI = current x
.col:
        shl bl, 1
        jnc .skip
        push di
        push dx
        push word [bp+4]
        call PutPixel
.skip:
        inc di
        loop .col
        pop cx
        inc dx
        loop .row

        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop bp
        ret 6

; ------------------------------------------------------------
; DrawHUD
; Purpose : Draw the top 16-pixel HUD strip (SCORE, COINS, WORLD,
;           TIME, LIVES, HEALTH) per Section 5.14.
; Inputs  : Reads score_hi/lo, coins, game_time, lives, hp
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawHUD:
        push ax

        ; Black background bar for HUD (row 0 = top 16 pixels)
        push word 0
        push word 0
        push word SCREEN_W
        push word 16
        push word COL_BLACK
        call FillRect

        ; SCORE (6 digits, zero-padded)
        push word 8
        push word 1
        push word hud_score
        push word COL_WHITE
        call DrawText
        push word 8
        push word 9
        push word COL_WHITE
        call DrawScore

        ; COINS (x + 2 digits)
        push word 72
        push word 1
        push word hud_coins
        push word COL_WHITE
        call DrawText
        push word 72
        push word 9
        push word 'X'
        push word COL_YELLOW
        call DrawChar
        xor ah, ah
        mov al, [coins]
        push word 80
        push word 9
        push ax
        push word 2
        push word COL_WHITE
        call DrawNumber

        ; WORLD 1-1 / 1-2
        push word 124
        push word 1
        push word hud_world
        push word COL_WHITE
        call DrawText
        mov ax, hud_w11
        cmp byte [current_level], 2
        je .w2
        cmp byte [current_level], 3
        je .w3
        jmp .draw_wstr
.w2:    mov ax, hud_w12
        jmp .draw_wstr
.w3:    mov ax, hud_w13
.draw_wstr:
        push word 132
        push word 9
        push ax
        push word COL_WHITE
        call DrawText

        ; TIME (3 digits, "hurry" red/white blink when < 100)
        mov ax, COL_WHITE
        cmp word [game_time], 100
        jae .draw_time
        test byte [frame], 4
        jz .draw_time
        mov ax, COL_RED
.draw_time:
        push word 176
        push word 1
        push word hud_time
        push ax
        call DrawText
        push word 180
        push word 9
        push word [game_time]
        push word 3
        push ax
        call DrawNumber

        ; LIVES (x + number)
        push word 220
        push word 1
        push word hud_lives
        push word COL_WHITE
        call DrawText
        push word 224
        push word 9
        push word 'X'
        push word COL_YELLOW
        call DrawChar
        xor ah, ah
        mov al, [lives]
        push word 232
        push word 9
        push ax
        push word 1
        push word COL_WHITE
        call DrawNumber

        ; HEALTH (two hearts: 1 filled if Small, 2 filled if Super)
        push word 268
        push word 1
        push word hud_health
        push word COL_WHITE
        call DrawText
        push word 278
        push word 8
        push word COL_RED
        call DrawHeart

        mov ax, COL_DGRAY
        cmp byte [hp], 2
        jb .draw_h2
        mov ax, COL_RED
.draw_h2:
        push word 290
        push word 8
        push ax
        call DrawHeart

        pop ax
        ret

; ------------------------------------------------------------
; ScoreFlagPole
; Purpose : Award flag pole points based on map row of Mario's feet
;           (Section 5.4: 2-3=5000, 4=2000, 5=800, 6-7=400, 8=100).
; Inputs  : Reads my_int, hp
; Outputs : Updates score via AddScore
; Regs    : None changed
; ------------------------------------------------------------
ScoreFlagPole:
        push ax

        call GetMarioHeight
        add ax, [my_int]
        dec ax                      ; feet pixel y
        shr ax, 4                   ; map row = feet_y / 16

        cmp ax, 3
        jbe .top
        cmp ax, 4
        je .r4
        cmp ax, 5
        je .r5
        cmp ax, 7
        jbe .r67
        mov ax, 100
        jmp .award
.top:
        mov ax, 5000
        jmp .award
.r4:
        mov ax, 2000
        jmp .award
.r5:
        mov ax, 800
        jmp .award
.r67:
        mov ax, 400
.award:
        push ax
        call AddScore

        pop ax
        ret

; ------------------------------------------------------------
; SpawnPopup(x, y, val)
; Purpose : Start a floating score pop-up above world (x, y).
; Inputs  : [bp+8]=x (pixels), [bp+6]=y (pixels), [bp+4]=score value
; Outputs : Populates an inactive slot in popups (or slot 0)
; Regs    : None changed
; ------------------------------------------------------------
SpawnPopup:
        push bp
        mov bp, sp
        push ax
        push cx
        push si

        mov si, popups
        mov cx, POP_MAX
.find:
        cmp byte [si], 0
        je .use
        add si, POP_SIZE
        loop .find
        mov si, popups              ; overwrite slot 0 if full
.use:
        mov byte [si], 20           ; 20 frames (~0.67 s at 30 Hz)
        mov ax, [bp+8]
        mov [si + 2], ax
        mov ax, [bp+6]
        mov [si + 4], ax
        mov ax, [bp+4]
        mov [si + 6], ax

        pop si
        pop cx
        pop ax
        pop bp
        ret 6

; ------------------------------------------------------------
; UpdatePopups
; Purpose : Float active score pop-ups upward and count down timers.
; Inputs  : Reads/updates popups
; Outputs : Updates popups
; Regs    : None changed
; ------------------------------------------------------------
UpdatePopups:
        push cx
        push si

        mov si, popups
        mov cx, POP_MAX
.loop:
        cmp byte [si], 0
        je .next
        dec byte [si]
        dec word [si + 4]           ; float upward 1 px/frame
.next:
        add si, POP_SIZE
        loop .loop

        pop si
        pop cx
        ret

; ------------------------------------------------------------
; DrawPopups
; Purpose : Draw active floating score pop-ups through camera_x.
; Inputs  : Reads popups, camera_x
; Outputs : Draws score numbers into [drawseg]
; Regs    : None changed
; ------------------------------------------------------------
DrawPopups:
        push ax
        push cx
        push si

        mov si, popups
        mov cx, POP_MAX
.loop:
        cmp byte [si], 0
        je .next
        mov ax, [si + 2]
        sub ax, [camera_x]
        cmp ax, 0
        jl .next
        cmp ax, SCREEN_W - 32
        jg .next
        cmp word [si + 4], 16
        jl .next
        cmp word [si + 4], SCREEN_H - 8
        jg .next

        push ax                     ; screen_x
        push word [si + 4]          ; y
        push word [si + 6]          ; points value
        push word 1                 ; min_digits
        push word COL_WHITE
        call DrawNumber
.next:
        add si, POP_SIZE
        loop .loop

        pop si
        pop cx
        pop ax
        ret

; ---- HUD labels & 8x8 heart bitmap ----
hud_score:  db "SCORE", 0
hud_coins:  db "COINS", 0
hud_world:  db "WORLD", 0
hud_w11:    db "1-1", 0
hud_w12:    db "1-2", 0
hud_w13:    db "1-3", 0
hud_time:   db "TIME", 0
hud_lives:  db "LIVES", 0
hud_health: db "HEALTH", 0

heart_bmp:
        db 00h, 66h, 0FFh, 0FFh, 0FFh, 7Eh, 3Ch, 18h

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
