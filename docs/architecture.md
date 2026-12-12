# Pong implementation architecture

## Runtime ownership

```mermaid
flowchart TD
    H[CTSU S1/S3 + GPIO S4/S5] --> I[Input Thread]
    I -->|latest PongInput under mutex| G[Game Thread]
    T[ThreadX timer, 10 ms] --> G
    GUI[GUIX touch events] -->|bounded command queue| G
    G -->|PongRenderState under mutex| D[Main / Display Thread]
    G -->|display event flag| D
    D --> GUIX[GUIX window draw callback]
    GUIX --> LCD[240x320 LCD]
```

The generated `main_thread` owns GUIX and is the Display Thread. The generated
`input_thread` retains the validated CTSU, GPIO and external-interrupt setup.
The generated `game_thread` owns the authoritative `PongGameState`; no other
thread writes gameplay state.

## Thread configuration

| Thread | Priority / threshold | Stack | Responsibility |
| --- | ---: | ---: | --- |
| Input Thread | 4 / 4 | 4096 bytes | CTSU scan, active-low GPIO read, debounce, input publication |
| Game Thread | 5 / 5 | 4096 bytes | fixed-period game update, commands, render publication |
| Main / Display Thread | generated GUIX configuration | 2048 bytes | GUIX input, event dispatch and drawing |

The benchmark temporarily changes Input and Game to priority/threshold 5 so
their scheduling interaction is controlled. Normal firmware keeps the
generated priorities and is the default (`PONG_CONTEXT_BENCHMARK (0)`).

## Finite-state machines

### Input Thread

`WAIT -> READ -> FILTER -> PUBLISH -> WAIT`

The thread starts a QE scan, consumes the current CTSU result including release
states, reads the two active-low mechanical inputs, applies the existing
debounce and publishes one complete `PongInput` snapshot. IRQ callbacks only
count edges and set pending bits; they do not execute game logic.

### Game Thread

`WAIT -> READ_INPUT -> UPDATE -> PUBLISH -> WAIT`

The thread waits on the 10 ms ThreadX timer semaphore, drains touchscreen
commands, copies the input snapshot, advances the pure-C engine by 0.010 s and
publishes every second update for the nominal 50 Hz display cadence.

### Pong game FSM

`MENU -> SERVE -> PLAYING -> PAUSED -> PLAYING`

`PLAYING` transitions to `GAME_OVER` when a player reaches 10 points.
Touch commands select start, pause/resume and restart; button input only affects
paddles. The game rules are implemented independently in [game.c](../src/game.c)
and [game.h](../src/game.h), so they can be tested on the host.

## Synchronization and data ownership

| Object | Purpose |
| --- | --- |
| `g_pong_input_mutex` | protects the latest input snapshot |
| `g_pong_render_mutex` | protects the latest render snapshot |
| `g_pong_game_tick` | periodic timer-to-Game-Thread notification |
| `g_pong_command_queue` | bounded GUIX-to-Game-Thread command queue |
| `g_touch_event_flags` | existing GUIX event group plus display/diagnostic flags |

The Game Thread is the only writer of `PongGameState`. The Display Thread reads
only `PongRenderState`. The generated SSP/QE configuration and validated LCD,
touch, CTSU, GPIO and IRQ initialization remain unchanged.

## Benchmark path

With `PONG_CONTEXT_BENCHMARK (1)`, the existing Input and Game Threads are
reused. The Game Thread releases the Input Thread with a semaphore, timestamps
with the Cortex-M DWT cycle counter, and yields with `tx_thread_relinquish()`.
The Input Thread records 100 samples and signals completion. The firmware
publishes raw samples and min/max/mean/median/standard-deviation values in
`g_pong_benchmark`; it then holds both benchmark threads so a debugger can read
the results. No additional benchmark thread is created.
