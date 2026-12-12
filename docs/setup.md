# Build and hardware test instructions

## Firmware build

From the project directory:

```powershell
Set-Location D:\Facultate\MASTER_I\Pong_CI\Debug
& 'C:\Renesas\Synergy\e2studio_v2025-01_ssp_v2.7.0\eclipse\plugins\com.renesas.ide.exttools.gnumake.win32.x86_64_4.3.1.v20240909-0854\mk\make.exe' clean all
```

The output files are `Debug/GUIApp.elf` and `Debug/GUIApp.srec`. Flash the ELF
with the existing `GUIApp Debug` J-Link configuration in e² studio.

## Host game-engine tests

```powershell
gcc -std=c99 -Wall -Wextra -Wpedantic -Isrc tests/test_game.c src/game.c -o tests/test_game.exe
& tests/test_game.exe
```

Expected output:

```text
game tests: PASS
```

## Board test

1. Flash the new Debug image and reset the SK-S7G2.
2. The screen shows `LOCAL TWO-PLAYER` and `TOUCH TO START`.
3. Touch the screen to start a serve.
4. Use S3 for Player 1 up, S1 for Player 1 down, and S4/S5 for Player 2.
5. Touch the top display area to pause/resume during serve or play.
6. On pause, touch the upper area to resume or the lower area to restart.
7. After a match reaches 10 points, touch the screen to restart.

The diagnostic mode remains available through the volatile
`g_pong_diagnostic_mode` debugger variable. Set it before or during execution
to restore the four-button diagnostic screen.

No flash, gameplay, frame-rate, latency or long-run stability result is claimed
by this document; those require the subsequent physical-board validation.
