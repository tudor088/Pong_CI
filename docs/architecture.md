# Pong implementation architecture

## Runtime responsibilities

```mermaid
flowchart TD
    B[CTSU S1/S3 + GPIO S4/S5] --> I[Input Thread]
    I -->|PongInput under mutex| G[Game Thread]
    T[ThreadX application timer, 10 ms] --> G
    GUI[GUIX touchscreen events] -->|bounded command queue| G
    G -->|PongRenderState under mutex| D[Display Thread: Main Thread]
    G -->|display event flag| D
    D --> GUI
    GUI --> LCD[LCD / GLCD / GUIX]
```

The generated `main_thread` owns GUIX and is the Display Thread. The generated
`input_thread` retains the validated CTSU, GPIO and IRQ handling. The generated
`game_thread` owns the authoritative `PongGameState` and is the only writer of
gameplay state.

## Thread FSMs

### Input Thread

`WAIT -> READ -> FILTER -> PUBLISH -> WAIT`

The thread periodically scans the QE CTSU instance, reads active-low GPIO
levels, applies the existing mechanical debounce, and publishes a complete
`PongInput` snapshot. IRQ callbacks only count/notifiy; they do not run game
logic.

### Game Thread

`WAIT -> READ_INPUT -> UPDATE -> PUBLISH -> WAIT`

The thread blocks on the 10 ms ThreadX timer semaphore, drains touchscreen
commands, copies the input snapshot, advances the pure-C engine by 0.010 s and
publishes every second update for the nominal 50 Hz display cadence.

### Display Thread

The existing GUIX Main Thread waits on the generated touch event group. Game
frame notifications and touch notifications are coalesced into GUIX redraw or
pen events. All drawing occurs in the registered GUIX window draw callback.

## Synchronization

| Object | Purpose |
| --- | --- |
| `g_pong_input_mutex` | Protects the latest input snapshot |
| `g_pong_render_mutex` | Protects the latest render snapshot |
| `g_pong_game_tick` | Timer-to-Game-Thread periodic notification |
| `g_pong_command_queue` | Bounded GUIX-to-Game-Thread command queue |
| `g_touch_event_flags` | Existing touch event group, also carries redraw flags |

The SSP/QE-generated configuration and validated hardware initialization remain
unchanged.
