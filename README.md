# Super Mario Engine (x86 Assembly, 16-bit Real Mode)

EL2003 — Computer Organization and Assembly Language (Semester Project)

## Team Members & Module Ownership

| Member       | Roll Number | Role                   | Modules Built                                                                                                                       |
| :----------- | :---------- | :--------------------- | :---------------------------------------------------------------------------------------------------------------------------------- |
| **Noor**     | `25F-0074`  | Graphics Engineer      | Modules 1–6 (Skeleton, Video Mode 13h, Map/Tiles, Sprites, Frame Buffer, Camera, Entity Rendering)                                  |
| **Rayan**    | `25F-0797`  | Rules & Flow Lead      | Modules 11, 13–15 (Bitmap Font, Decimal Conversion, HUD, Screens, Enemies & Shells, State Machine, Win/Lose/Reset)                  |
| **Armaghan** | `25F-0001`  | Systems & Physics Lead | Modules 7–10, 12 (Keyboard ISR, Timer & Clock, 8.8 Fixed-Point Physics, Tile & Entity Collision, Blocks/Coins/Mushroom, Debug Keys) |

---

## Build and Run (DOSBox)

From **DOSBox v0.74-3** (or later):

```bat
mount c d:\Codes\coal\Super_Mario_x16
c:
build
MARIO
```

`build.bat` runs:
```bat
nasm -f bin -I src\ src\main.asm -o MARIO.COM
```

---

## Controls (Appendix A.3)

| Key | Action |
| :--- | :--- |
| **Left / Right Arrow** | Walk left / right |
| **Left Shift** | Hold to run |
| **Space** | Jump (hold for higher jump) |
| **Up / Down Arrow** | Move Title menu highlight |
| **P** | Pause / Resume |
| **Enter** | Select menu option / Continue on end screens |
| **Esc** | Return to Title screen / Exit from Title |

### Debug Keys (for Section 7.7 Testing)
* **`T` (while playing):** Sets `game_time` to `5` seconds (to test clock-zero death).
* **`C` (while playing):** Sets `coins` to `99` (to test 100-coin extra life).

---

## Memory Choices

* **Off-Screen Frame Buffer (64,000 bytes):** Placed in the free 64 KB segment directly above the `.COM` program (`CS + 1000h`), verified not to overlap VGA video memory (`0A000h - 0FA0h`) in `AllocFrameBuffer` (`src/framebuf.inc`). Every frame is drawn into `[drawseg]` (`fbseg`) and copied to `0A000h` once per timer tick via `REP MOVSW` (`FlipFrame`). If `CS + 1000h` is unavailable, `drawseg` falls back to `0A000h`.
* **Dual Level Map Copies:** `level_orig` (720 bytes) is populated once by `InitMap` and never modified; `level_work` (720 bytes) is modified during gameplay (broken bricks, emptied `?` blocks, collected coins) and restored via `REP MOVSB` (`ResetMap`).
* **Dual Enemy Table Copies:** `enemies_init` stores the initial enemy layout and `InitEnemies` restores `enemies` via `REP MOVSB` on level reset.

---

## Game States (Section 5.12)

The game is driven by a state variable (`state`) and a jump table (`state_table` in `src/states.inc`):

1. **`TITLE` (`0`):** Displays the Title screen (`START GAME` / `EXIT`). `Up`/`Down` moves the cursor; `Enter` starts a new game or exits; `Esc` exits.
2. **`PLAYING` (`1`):** Runs the 10-step Section 5.13 frame loop (timer tick, input, Mario physics & tile collision, enemies & mushroom, overlap/coin/power-up resolution, 1-second clock & invulnerability countdown, death/flag checks, camera update, frame buffer draw & flip).
3. **`PAUSED` (`2`):** Freezes physics, enemies, and clock, displaying the `PAUSED` overlay over the current frame. `P` resumes; `Esc` returns to `TITLE`.
4. **`DYING` (`3`):** Freezes controls/clock and plays the ~1.5 s death hop/fall animation (skipping the upward hop on pit deaths). Decrements `lives` and transitions to `LIFE_LOST` (if `lives > 0`) or `GAME_OVER` (`lives == 0`).
5. **`LIFE_LOST` (`4`):** Shows `WORLD 1-1` and remaining lives for ~2 seconds, then calls `ResetLevel` and returns to `PLAYING`.
6. **`WIN` (`5`):** Awards flag-pole height points (`ScoreFlagPole`), slides Mario down the pole, walks him toward the castle, adds `game_time * 50` bonus points, and transitions to `LEVEL_COMPLETE`.
7. **`LEVEL_COMPLETE` (`6`):** Displays score, coins, time left, time bonus, and final score. `Enter` returns to `TITLE`.
8. **`GAME_OVER` (`7`):** Displays final score, coins, and time. `Enter` returns to `TITLE`.
9. **`EXIT` (`8`):** Restores the original `INT 1Ch` timer and `INT 09h` keyboard vectors, restores 80x25 text mode (`03h`), and exits cleanly to DOS (`INT 21h / 4C00h`).

---

## Bonus Features Implemented

1. **Walking Animation:** Alternating standing/running poses for Mario (`mx_int & 8`) and mirrored walking frames for Goombas (`frame & 8`) in `src/render.inc`.
2. **"Hurry" Blink:** When `TIME < 100`, the `TIME` HUD label and digits flash red/white every 4 frames (`src/mod13hud.inc`).
3. **Score Pop-ups:** Floating point values (`+50`, `+100`, `+200`, `+400`, `+500`, `+1000`, etc.) rise above coins, blocks, mushrooms, and defeated enemies (`src/mod13hud.inc`, `src/render.inc`).
4. **Parallax Clouds & Bushes:** Background clouds and bushes scroll at half camera speed (`camera_x / 2`) behind the level tiles (`DrawBackdrop` in `src/render.inc`).
5. **PC Speaker Sound Effects:** Non-blocking PIT Channel 2 (`port 42h/43h/61h`) frequency sweeps for jumping, coins, brick breaks, mushrooms, stomps, kicks, damage, death, and flag pole win (`src/sound.inc`).
6. **Saved High Score:** Loads and saves the 32-bit all-time high score in `HISCORE.DAT` via DOS `INT 21h` (`src/hiscore.inc`) and displays it on Title, Level Complete, and Game Over screens.
7. **Multiple Levels (World 1-1, 1-2 & 1-3) & Level Select:** Select between World 1-1 (daytime), World 1-2 (night), and World 1-3 (underground/castle) from the Level Select menu (`src/screens.inc`, `src/states.inc`, `src/mod03map.inc`). Completing a level carries score, coins, lives, and HP forward into the next level so the cumulative total feeds into `HISCORE.DAT`.

---

## Deviations & Known Limitations

* **Timer Rate (30 Hz):** `InstallTimer` reprograms PIT Channel 0 to divisor `39772` (`30.00 Hz`, `30` ticks = `1` second) and `RestoreTimer` restores the default `18.2 Hz` divisor (`0` = `65536`) on exit.
* **Super Mario Sprite:** `DrawMario` uses `F_STRETCH` (vertical 2x scaling of the 16x16 Mario sprites) for 16x32 Super Mario instead of separate 16x32 bitmaps.
* **Single Level:** Only World 1-1 (60x12 tiles) is included.
