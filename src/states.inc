; states.inc - Module 14 (Phase 5): Game state machine and frame order
; Procedures: KeyJustPressed, FlipIfBuffered, RunStateMachine,
;             StateTitle, StatePlaying, StatePaused, StateDying,
;             StateLifeLost, StateWin, StateComplete, StateGameOver, StateExit,
;             ResetLevel, NewGame

; ------------------------------------------------------------
; FlipIfBuffered
; Purpose : Copy frame buffer to VGA memory if fbseg != 0.
; Inputs  : Reads fbseg
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
FlipIfBuffered:
        cmp word [fbseg], 0
        je .done
        call FlipFrame
.done:
        ret

; ------------------------------------------------------------
; KeyJustPressed(key_code, prev_addr)
; Purpose : Return AX = 1 only on the frame key_table[key_code]
;           transitions from 0 to 1. Updates *prev_addr.
; Inputs  : [bp+6]=key_code, [bp+4]=address of prev byte
; Outputs : AX = 1 if just pressed, 0 otherwise
; Regs    : AX (output)
; ------------------------------------------------------------
KeyJustPressed:
        push bp
        mov bp, sp
        push bx
        push si

        mov bx, [bp+6]
        mov al, [key_table + bx]    ; current state (0 or 1)
        mov si, [bp+4]
        mov ah, [si]                ; previous state
        mov [si], al                ; update previous state

        cmp al, 1
        jne .no
        cmp ah, 0
        jne .no
        mov ax, 1
        jmp .done
.no:
        xor ax, ax
.done:
        pop si
        pop bx
        pop bp
        ret 4

; ------------------------------------------------------------
; RunStateMachine
; Purpose : Dispatch to the current state handler via jump table
;           indexed by [state] (Section 5.12).
; Inputs  : Reads [state]
; Outputs : None
; Regs    : None changed
; ------------------------------------------------------------
RunStateMachine:
        push bx

        xor bh, bh
        mov bl, [state]
        cmp bl, ST_LVLSEL
        ja .done
        shl bx, 1
        call [state_table + bx]

.done:
        pop bx
        ret

state_table:
        dw StateTitle
        dw StatePlaying
        dw StatePaused
        dw StateDying
        dw StateLifeLost
        dw StateWin
        dw StateComplete
        dw StateGameOver
        dw StateExit
        dw StateLevelSelect

; ------------------------------------------------------------
; StateTitle (ST_TITLE = 0)
; ------------------------------------------------------------
StateTitle:
        push ax

        ; Up / Down moves menu highlight
        push word KEY_UP
        push word prev_up
        call KeyJustPressed
        test ax, ax
        jz .chk_down
        xor byte [menu_choice], 1

.chk_down:
        push word KEY_DOWN
        push word prev_down
        call KeyJustPressed
        test ax, ax
        jz .chk_esc
        xor byte [menu_choice], 1

.chk_esc:
        push word KEY_ESC
        push word prev_esc
        call KeyJustPressed
        test ax, ax
        jz .chk_enter
        mov byte [state], ST_EXIT
        jmp .draw

.chk_enter:
        push word KEY_ENTER
        push word prev_enter
        call KeyJustPressed
        test ax, ax
        jz .draw

        cmp byte [menu_choice], 0
        jne .exit_chosen
        mov byte [state], ST_LVLSEL
        jmp .draw

.exit_chosen:
        mov byte [state], ST_EXIT

.draw:
        call DrawTitleScreen
        call FlipIfBuffered

        pop ax
        ret

; ------------------------------------------------------------
; StateLevelSelect (ST_LVLSEL = 9)
; ------------------------------------------------------------
StateLevelSelect:
        push ax

        push word KEY_UP
        push word prev_up
        call KeyJustPressed
        test ax, ax
        jz .chk_down
        cmp byte [lvl_choice], 0
        je .wrap_up
        dec byte [lvl_choice]
        jmp .chk_down
.wrap_up:
        mov byte [lvl_choice], 2

.chk_down:
        push word KEY_DOWN
        push word prev_down
        call KeyJustPressed
        test ax, ax
        jz .chk_esc
        inc byte [lvl_choice]
        cmp byte [lvl_choice], 3
        jb .chk_esc
        mov byte [lvl_choice], 0

.chk_esc:
        push word KEY_ESC
        push word prev_esc
        call KeyJustPressed
        test ax, ax
        jz .chk_enter
        mov byte [state], ST_TITLE
        jmp .draw

.chk_enter:
        push word KEY_ENTER
        push word prev_enter
        call KeyJustPressed
        test ax, ax
        jz .draw

        mov al, [lvl_choice]
        inc al                      ; 1 = World 1-1, 2 = World 1-2
        mov [current_level], al
        call NewGame
        mov byte [state], ST_PLAYING

.draw:
        call DrawLevelSelectScreen
        call FlipIfBuffered

        pop ax
        ret

; ------------------------------------------------------------
; StatePlaying (ST_PLAYING = 1) - Section 5.13 10-step frame order
; ------------------------------------------------------------
StatePlaying:
        push ax

        ; Step 2: Check P (pause) and Esc (back to title)
        push word KEY_P
        push word prev_p
        call KeyJustPressed
        test ax, ax
        jz .chk_esc
        call StopSound
        mov byte [state], ST_PAUSED
        jmp near .done

.chk_esc:
        push word KEY_ESC
        push word prev_esc
        call KeyJustPressed
        test ax, ax
        jz .chk_debug
        mov byte [state], ST_TITLE
        jmp near .done

.chk_debug:
        ; Debug keys (listed in README per Section 7.7)
        cmp byte [key_table + KEY_T], 1
        jne .chk_dbg_c
        mov word [game_time], 5
.chk_dbg_c:
        cmp byte [key_table + KEY_C], 1
        jne .step3
        mov byte [coins], 99

.step3:
        ; Step 3: Mario physics & one-axis-at-a-time tile collision
        call UpdateMarioPhysics
        call MoveMarioAndCollide

        ; Step 4: Update enemies, shells, mushroom, and score pop-ups
        call UpdateEnemies
        call UpdateMushroom
        call UpdatePopups

        ; Step 5: Resolve Mario vs enemies, map coins, and mushroom
        call CheckEnemyCollisions
        call CheckMapCoins
        call CheckMushroomPickup

        ; Step 6: Countdown clock (once/sec) and invulnerability timer
        call UpdateClock
        cmp byte [invuln_timer], 0
        je .step7
        dec byte [invuln_timer]

.step7:
        ; Step 7: Check death (damage, pit, time=0) and flag pole
        cmp byte [mario_dead], 1
        je .go_dying
        cmp byte [pit_fell], 1
        je .go_dying
        cmp word [game_time], 0
        je .go_dying
        cmp byte [flag_touched], 1
        je .go_win
        jmp .step8

.go_dying:
        mov word [state_timer], 0
        mov byte [state], ST_DYING
        jmp .step8

.go_win:
        mov word [state_timer], 0
        mov byte [state], ST_WIN

.step8:
        ; Step 8: Update camera and stop vx if against left wall
        call UpdateCamera
        mov ax, [mx_int]
        cmp ax, [camera_x]
        jne .step9_10
        cmp word [mario_vx], 0
        jge .step9_10
        mov word [mario_vx], 0

.step9_10:
        ; Steps 9-10: Draw world + HUD and flip frame buffer
        call DrawWorld

.done:
        pop ax
        ret

; ------------------------------------------------------------
; StatePaused (ST_PAUSED = 2)
; ------------------------------------------------------------
StatePaused:
        push ax

        push word KEY_P
        push word prev_p
        call KeyJustPressed
        test ax, ax
        jz .chk_esc
        mov byte [state], ST_PLAYING
        jmp .done

.chk_esc:
        push word KEY_ESC
        push word prev_esc
        call KeyJustPressed
        test ax, ax
        jz .draw
        mov byte [state], ST_TITLE
        jmp .done

.draw:
        call DrawPauseScreen
        call FlipIfBuffered

.done:
        pop ax
        ret

; ------------------------------------------------------------
; StateDying (ST_DYING = 3) - Section 5.8 death animation (~1.5 s)
; ------------------------------------------------------------
StateDying:
        push ax

        cmp word [state_timer], 0
        jne .animate
        push word 1600
        push word 220
        push word 12
        call PlaySound
        ; Initial frame: upward hop unless pit death
        mov word [mario_vy], JUMP_VEL
        cmp byte [pit_fell], 1
        jne .animate
        mov word [mario_vy], 0

.animate:
        inc word [state_timer]
        mov ax, [mario_vy]
        add ax, GRAVITY
        push ax
        push word JUMP_VEL
        push word MAX_FALL
        call FP_Clamp
        mov [mario_vy], ax

        add [my_frac], al
        mov al, ah
        cbw
        adc [my_int], ax

        call DrawWorld

        cmp word [my_int], 200
        jl .done
        cmp word [state_timer], 40
        jb .done

        dec byte [lives]
        cmp byte [lives], 0
        je .game_over
        mov word [state_timer], 60  ; 2 seconds for Life-lost screen at 30 Hz
        mov byte [state], ST_LIFELOST
        jmp .done
.game_over:
        call SaveHighScore
        mov byte [state], ST_GAMEOVER
.done:
        pop ax
        ret

; ------------------------------------------------------------
; StateLifeLost (ST_LIFELOST = 4)
; ------------------------------------------------------------
StateLifeLost:
        call DrawLifeLostScreen
        call FlipIfBuffered
        cmp word [state_timer], 0
        je .restart
        dec word [state_timer]
        ret
.restart:
        call ResetLevel
        mov byte [state], ST_PLAYING
        ret

; ------------------------------------------------------------
; StateWin (ST_WIN = 5) - Section 5.11 flag slide, walk & time bonus
; ------------------------------------------------------------
StateWin:
        push ax
        push bx
        push dx

        cmp word [state_timer], 0
        jne .tick
        call ScoreFlagPole
        push word 1400
        push word -100
        push word 8
        call PlaySound

.tick:
        inc word [state_timer]
        cmp word [state_timer], 30
        ja .walk_castle

        ; Slide down flag pole to row 9 ground (feet at y = 160)
        cmp word [flag_y], 128
        jge .slide_mario
        add word [flag_y], 3
        cmp word [flag_y], 128
        jle .slide_mario
        mov word [flag_y], 128
.slide_mario:
        call GetMarioHeight
        mov bx, 160
        sub bx, ax                  ; target top y
        mov ax, [my_int]
        cmp ax, bx
        jge .draw
        add ax, 3
        cmp ax, bx
        jle .set_y
        mov ax, bx
.set_y:
        mov [my_int], ax
        jmp .draw

.walk_castle:
        cmp word [state_timer], 60
        ja .finish_win
        cmp word [mx_int], 944
        jae .draw
        inc word [mx_int]
        jmp .draw

.finish_win:
        mov ax, [game_time]
        mov bx, 50
        mul bx                      ; AX = game_time * 50 (max 300*50 = 15000)
        mov [time_bonus], ax
        push ax
        call AddScore
        call SaveHighScore
        mov byte [state], ST_COMPLETE
        jmp .done

.draw:
        call DrawWorld
.done:
        pop dx
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; StateComplete (ST_COMPLETE = 6)
; ------------------------------------------------------------
StateComplete:
        push ax
        push bx
        call DrawLevelCompleteScreen
        call FlipIfBuffered

        push word KEY_ENTER
        push word prev_enter
        call KeyJustPressed
        test ax, ax
        jz .done

        cmp byte [current_level], 3
        jae .back_title

        ; Carry forward score, coins, lives, and hp into next level
        inc byte [current_level]
        mov bl, [hp]
        push bx
        call InitMap
        call ResetLevel
        pop bx
        mov [hp], bl
        mov byte [state], ST_PLAYING
        jmp .done

.back_title:
        mov byte [state], ST_TITLE
.done:
        pop bx
        pop ax
        ret

; ------------------------------------------------------------
; StateGameOver (ST_GAMEOVER = 7)
; ------------------------------------------------------------
StateGameOver:
        push ax
        call DrawGameOverScreen
        call FlipIfBuffered

        push word KEY_ENTER
        push word prev_enter
        call KeyJustPressed
        test ax, ax
        jz .done
        mov byte [state], ST_TITLE
.done:
        pop ax
        ret

; ------------------------------------------------------------
; StateExit (ST_EXIT = 8)
; ------------------------------------------------------------
StateExit:
        ret

; ------------------------------------------------------------
; ResetLevel & NewGame (Module 15 baseline)
; ------------------------------------------------------------
ResetLevel:
        call ResetMap
        call InitEnemies
        mov word [camera_x], 0
        mov word [mx_int], 32
        mov byte [mx_frac], 0
        mov word [my_int], 144
        mov byte [my_frac], 0
        mov word [prev_my_int], 144
        mov word [mario_vx], 0
        mov word [mario_vy], 0
        mov byte [on_ground], 1
        mov byte [mario_facing], 0
        mov byte [mario_pose], 0
        mov byte [hp], 1
        mov byte [invuln_timer], 0
        mov byte [stomp_chain], 0
        mov byte [mush_active], 0
        mov byte [pop_coin_timer], 0
        mov byte [popups], 0
        mov byte [popups + POP_SIZE], 0
        call StopSound
        mov word [flag_y], 36
        mov byte [mario_dead], 0
        mov byte [pit_fell], 0
        mov byte [flag_touched], 0
        mov word [game_time], 300
        mov byte [sec_ticks], 0
        ret

NewGame:
        mov byte [lives], 3
        mov byte [coins], 0
        mov word [score_lo], 0
        mov word [score_hi], 0
        mov word [time_bonus], 0
        call InitMap
        call ResetLevel
        ret
