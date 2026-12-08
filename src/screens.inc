; screens.inc - Module 14 (Phase 3): Title, Pause, Life-lost, Level Complete, Game Over
; Procedures: DrawBoxBorder, DrawTitleScreen, DrawPauseScreen,
;             DrawLifeLostScreen, DrawLevelCompleteScreen, DrawGameOverScreen

; ------------------------------------------------------------
; DrawBoxBorder(x, y, w, h, fill_col, border_col)
; Purpose : Draw a filled rectangle with a 2-pixel coloured border.
; Inputs  : [bp+14]=x, [bp+12]=y, [bp+10]=w, [bp+8]=h,
;           [bp+6]=fill_col, [bp+4]=border_col
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawBoxBorder:
        push bp
        mov bp, sp
        push ax

        ; Outer border rectangle
        push word [bp+14]
        push word [bp+12]
        push word [bp+10]
        push word [bp+8]
        push word [bp+4]
        call FillRect

        ; Inner filled rectangle (inset by 2 pixels on each side)
        mov ax, [bp+14]
        add ax, 2
        push ax
        mov ax, [bp+12]
        add ax, 2
        push ax
        mov ax, [bp+10]
        sub ax, 4
        push ax
        mov ax, [bp+8]
        sub ax, 4
        push ax
        push word [bp+6]
        call FillRect

        pop ax
        pop bp
        ret 12

; ------------------------------------------------------------
; DrawTitleScreen
; Purpose : Draw the Title screen with brick border, title banner,
;           START GAME / EXIT menu highlight, and ground sprites.
; Inputs  : Reads menu_choice (0 = START GAME, 1 = EXIT)
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawTitleScreen:
        push ax
        push cx
        push dx

        push word COL_SKY
        call ClearFrame

        ; Draw brick border along top (y=0) and ground along bottom (y=176)
        xor dx, dx                  ; DX = x pixel (0..304)
        mov cx, 20
.border_col:
        push dx
        push word 0
        push word 2                 ; tile 2 = Brick
        call DrawTile
        push dx
        push word 176
        push word 1                 ; tile 1 = Ground
        call DrawTile
        add dx, 16
        loop .border_col

        ; Title text with 1px black shadow
        push word 117
        push word 37
        push word scr_title1
        push word COL_BLACK
        call DrawText
        push word 116
        push word 36
        push word scr_title1
        push word COL_RED
        call DrawText

        push word 136
        push word 52
        push word scr_title2
        push word COL_WHITE
        call DrawText

        ; Menu box
        push word 88
        push word 84
        push word 144
        push word 56
        push word COL_BLACK
        push word COL_WHITE
        call DrawBoxBorder

        ; Menu options (selected item highlighted in gold + underlined)
        mov ax, COL_YELLOW
        cmp byte [menu_choice], 0
        je .start_col
        mov ax, COL_WHITE
.start_col:
        push word 116
        push word 98
        push word scr_start
        push ax
        call DrawText

        mov ax, COL_YELLOW
        cmp byte [menu_choice], 1
        je .exit_col
        mov ax, COL_WHITE
.exit_col:
        push word 116
        push word 118
        push word scr_exit
        push ax
        call DrawText

        ; Menu highlight cursor '>' and gold underline
        mov ax, 98
        mov cx, 80                  ; underline width for "START GAME"
        cmp byte [menu_choice], 0
        je .draw_cursor
        mov ax, 118
        mov cx, 32                  ; underline width for "EXIT"
.draw_cursor:
        push word 100
        push ax
        push word '>'
        push word COL_YELLOW
        call DrawChar

        add ax, 9                   ; 1 px below 8px text
        push word 116
        push ax
        push cx
        push word 2
        push word COL_YELLOW
        call FillRect

        ; High score banner below menu box
        push word 96
        push word 148
        push word scr_top_score
        push word COL_YELLOW
        call DrawText
        push word 176
        push word 148
        push word COL_WHITE
        call DrawHighScore

        ; Decorative Mario and Goomba on ground (y = 160)
        push word 48
        push word 160
        push word spr_mario_stand
        push word 0
        call DrawSprite

        push word 256
        push word 160
        push word spr_goomba
        push word 0
        call DrawSprite

        ; Footer bar
        push word 56
        push word 180
        push word scr_footer
        push word COL_WHITE
        call DrawText

        pop dx
        pop cx
        pop ax
        ret

; ------------------------------------------------------------
; DrawLevelSelectScreen
; Purpose : Draw the Level Select menu (WORLD 1-1 / WORLD 1-2)
;           with gold highlight and underline.
; Inputs  : Reads lvl_choice (0 = World 1-1, 1 = World 1-2)
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawLevelSelectScreen:
        push ax
        push cx

        push word COL_BLACK
        call ClearFrame

        push word 56
        push word 32
        push word 208
        push word 136
        push word COL_BLACK
        push word COL_YELLOW
        call DrawBoxBorder

        push word 112
        push word 46
        push word scr_sel_lvl
        push word COL_YELLOW
        call DrawText

        ; Option 0: WORLD 1-1
        mov ax, COL_YELLOW
        cmp byte [lvl_choice], 0
        je .l1_col
        mov ax, COL_WHITE
.l1_col:
        push word 124
        push word 72
        push word scr_world11
        push ax
        call DrawText

        ; Option 1: WORLD 1-2
        mov ax, COL_YELLOW
        cmp byte [lvl_choice], 1
        je .l2_col
        mov ax, COL_WHITE
.l2_col:
        push word 124
        push word 92
        push word scr_world12
        push ax
        call DrawText

        ; Option 2: WORLD 1-3
        mov ax, COL_YELLOW
        cmp byte [lvl_choice], 2
        je .l3_col
        mov ax, COL_WHITE
.l3_col:
        push word 124
        push word 112
        push word scr_world13
        push ax
        call DrawText

        ; Highlight cursor '>' and underline
        mov ax, 72
        cmp byte [lvl_choice], 1
        jb .l_cur
        ja .l_cur3
        mov ax, 92
        jmp .l_cur
.l_cur3:
        mov ax, 112
.l_cur:
        push word 108
        push ax
        push word '>'
        push word COL_YELLOW
        call DrawChar

        add ax, 9
        push word 124
        push ax
        push word 72
        push word 2
        push word COL_YELLOW
        call FillRect

        push word 108
        push word 144
        push word scr_esctitle
        push word COL_LGRAY
        call DrawText

        pop cx
        pop ax
        ret

; ------------------------------------------------------------
; DrawPauseScreen
; Purpose : Draw the PAUSED overlay box over the current frame.
; Inputs  : None
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawPauseScreen:
        push word 72
        push word 68
        push word 176
        push word 60
        push word COL_BLACK
        push word COL_YELLOW
        call DrawBoxBorder

        push word 136
        push word 80
        push word scr_paused
        push word COL_YELLOW
        call DrawText

        push word 92
        push word 98
        push word scr_resume
        push word COL_WHITE
        call DrawText

        push word 108
        push word 112
        push word scr_esctitle
        push word COL_LGRAY
        call DrawText
        ret

; ------------------------------------------------------------
; DrawLifeLostScreen
; Purpose : Draw the Life-lost screen (WORLD 1-1, Mario icon, x lives).
; Inputs  : Reads lives
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawLifeLostScreen:
        push ax

        push word COL_BLACK
        call ClearFrame

        mov ax, scr_world11
        cmp byte [current_level], 2
        je .w2
        cmp byte [current_level], 3
        je .w3
        jmp .draw_w
.w2:    mov ax, scr_world12
        jmp .draw_w
.w3:    mov ax, scr_world13
.draw_w:
        push word 124
        push word 52
        push ax
        push word COL_WHITE
        call DrawText

        push word 124
        push word 84
        push word spr_mario_stand
        push word 0
        call DrawSprite

        push word 152
        push word 88
        push word 'X'
        push word COL_WHITE
        call DrawChar

        xor ah, ah
        mov al, [lives]
        push word 172
        push word 88
        push ax
        push word 1
        push word COL_WHITE
        call DrawNumber

        push word 120
        push word 124
        push word scr_livesleft
        push word COL_YELLOW
        call DrawText

        pop ax
        ret

; ------------------------------------------------------------
; DrawLevelCompleteScreen
; Purpose : Draw the Level Complete summary with score, coins,
;           time left, time bonus, and final score.
; Inputs  : Reads score_hi/lo, coins, game_time, time_bonus
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawLevelCompleteScreen:
        push ax

        push word COL_BLACK
        call ClearFrame

        push word 32
        push word 24
        push word 256
        push word 152
        push word COL_BLACK
        push word COL_YELLOW
        call DrawBoxBorder

        push word 100
        push word 36
        push word scr_lvlcomp
        push word COL_YELLOW
        call DrawText

        ; SCORE
        push word 56
        push word 60
        push word scr_lbl_score
        push word COL_WHITE
        call DrawText
        push word 172
        push word 60
        push word COL_WHITE
        call DrawScore

        ; COINS
        push word 56
        push word 76
        push word scr_lbl_coins
        push word COL_WHITE
        call DrawText
        xor ah, ah
        mov al, [coins]
        push word 172
        push word 76
        push ax
        push word 2
        push word COL_WHITE
        call DrawNumber

        ; TIME LEFT
        push word 56
        push word 92
        push word scr_lbl_time
        push word COL_WHITE
        call DrawText
        push word 172
        push word 92
        push word [game_time]
        push word 3
        push word COL_WHITE
        call DrawNumber

        ; TIME BONUS
        push word 56
        push word 108
        push word scr_lbl_bonus
        push word COL_WHITE
        call DrawText
        push word 172
        push word 108
        push word [time_bonus]
        push word 1
        push word COL_YELLOW
        call DrawNumber

        ; FINAL SCORE & HIGH SCORE
        push word 56
        push word 122
        push word scr_lbl_final
        push word COL_WHITE
        call DrawText
        push word 172
        push word 122
        push word COL_YELLOW
        call DrawScore

        push word 56
        push word 136
        push word scr_lbl_hi
        push word COL_WHITE
        call DrawText
        push word 172
        push word 136
        push word COL_LGREEN
        call DrawHighScore

        mov ax, scr_enter_lvl2
        cmp byte [current_level], 1
        je .draw_msg
        mov ax, scr_enter_lvl3
        cmp byte [current_level], 2
        je .draw_msg
        mov ax, scr_enter_cont
.draw_msg:
        push word 56
        push word 154
        push ax
        push word COL_LGREEN
        call DrawText

        pop ax
        ret

; ------------------------------------------------------------
; DrawGameOverScreen
; Purpose : Draw the Game Over screen with final score, coins, time.
; Inputs  : Reads score_hi/lo, coins, game_time
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
DrawGameOverScreen:
        push ax

        push word COL_BLACK
        call ClearFrame

        push word 32
        push word 32
        push word 256
        push word 136
        push word COL_BLACK
        push word COL_RED
        call DrawBoxBorder

        push word 124
        push word 48
        push word scr_gameover
        push word COL_RED
        call DrawText

        push word 64
        push word 74
        push word scr_lbl_final
        push word COL_WHITE
        call DrawText
        push word 176
        push word 74
        push word COL_YELLOW
        call DrawScore

        push word 64
        push word 90
        push word scr_lbl_hi
        push word COL_WHITE
        call DrawText
        push word 176
        push word 90
        push word COL_LGREEN
        call DrawHighScore

        push word 64
        push word 108
        push word scr_lbl_coins
        push word COL_WHITE
        call DrawText
        xor ah, ah
        mov al, [coins]
        push word 120
        push word 108
        push ax
        push word 2
        push word COL_YELLOW
        call DrawNumber

        push word 168
        push word 108
        push word scr_lbl_time
        push word COL_WHITE
        call DrawText
        push word 216
        push word 108
        push word [game_time]
        push word 3
        push word COL_YELLOW
        call DrawNumber

        push word 60
        push word 138
        push word scr_enter_title
        push word COL_LGREEN
        call DrawText

        pop ax
        ret

; ---- Screen strings ----
scr_title1:      db "SUPER MARIO", 0
scr_title2:      db "ENGINE", 0
scr_start:       db "START GAME", 0
scr_exit:        db "EXIT", 0
scr_footer:      db "COAL PROJECT  SUPER MARIO", 0
scr_paused:      db "PAUSED", 0
scr_resume:      db "PRESS P TO RESUME", 0
scr_esctitle:    db "ESC FOR TITLE", 0
scr_world11:     db "WORLD 1-1", 0
scr_world12:     db "WORLD 1-2", 0
scr_world13:     db "WORLD 1-3", 0
scr_sel_lvl:     db "SELECT LEVEL", 0
scr_livesleft:   db "LIVES LEFT", 0
scr_lvlcomp:     db "LEVEL COMPLETE!", 0
scr_gameover:    db "GAME OVER", 0
scr_lbl_score:   db "SCORE", 0
scr_lbl_coins:   db "COINS", 0
scr_lbl_time:    db "TIME", 0
scr_lbl_bonus:   db "TIME BONUS", 0
scr_lbl_final:   db "FINAL SCORE", 0
scr_lbl_hi:      db "HIGH SCORE", 0
scr_top_score:   db "TOP SCORE", 0
scr_enter_cont:  db "PRESS ENTER TO CONTINUE", 0
scr_enter_lvl2:  db "PRESS ENTER FOR WORLD 1-2", 0
scr_enter_lvl3:  db "PRESS ENTER FOR WORLD 1-3", 0
scr_enter_title: db "PRESS ENTER FOR THE TITLE", 0
