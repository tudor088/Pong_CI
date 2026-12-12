# Build, benchmark and hardware test instructions

## Firmware build

From the project directory:

```powershell
Set-Location D:\Facultate\MASTER_I\Pong_CI\Debug
& 'C:\Renesas\Synergy\e2studio_v2025-01_ssp_v2.7.0\eclipse\plugins\com.renesas.ide.exttools.gnumake.win32.x86_64_4.3.1.v20240909-0854\mk\make.exe' clean all
```

The generated image is `Debug/GUIApp.elf`; `Debug/GUIApp.srec` is also
generated. Flash the normal image with the existing `GUIApp Debug` J-Link
configuration in e² studio.

The normal build currently links with:

```text
text 260204  data 3216  bss 479960  dec 743380
```

These are linker results, not a claim of hardware timing or stability.

## Host game-engine tests

```powershell
gcc -std=c99 -Wall -Wextra -Wpedantic -Isrc tests/test_game.c src/game.c -o tests/test_game.exe
& tests/test_game.exe
```

Expected output: `game tests: PASS`.

## Normal board test

1. Build with `PONG_CONTEXT_BENCHMARK (0)` and flash `Debug/GUIApp.elf`.
2. Reset the SK-S7G2. The LCD shows `LOCAL TWO-PLAYER` and `TOUCH TO START`.
3. Touch the screen to start a serve.
4. Use S3 for Player 1 up, S1 for Player 1 down, and S4/S5 for Player 2.
5. Touch the upper display area to pause/resume during serve or play.
6. While paused, touch the upper area to resume or the lower area to restart.
7. After a player reaches 10 points, touch the screen to restart.

The optional diagnostic screen is controlled by the volatile debugger variable
`g_pong_diagnostic_mode`. Set it to `true` before or during execution to inspect
the four controls without changing the validated hardware initialization.

## Context-switch benchmark

1. Change only `PONG_CONTEXT_BENCHMARK` in [pong_app.h](../src/pong_app.h) from
   `0` to `1`.
2. Run `clean all`, flash the resulting image and start a debug session.
3. Wait until `g_pong_benchmark.complete` becomes `true`.
4. Inspect `g_pong_benchmark.valid_samples`, `samples[100]`, and the calculated
   cycle/us fields in the debugger Expressions view.
5. Stop the target, restore the macro to `0`, rebuild and flash the normal game.

The benchmark is intentionally not the playable firmware. It uses only the
existing Input and Game Threads, 100 samples, DWT timestamps, semaphores and
`tx_thread_relinquish()`.

## Runtime measurements

In normal firmware, inspect [measurements.md](measurements.md) for the debugger
variables and reset `g_pong_performance_reset_request` to `true` between runs.
All physical-board results must be recorded from the actual board; no values
are pre-filled by the source or documentation.
