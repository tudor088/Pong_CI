# Multiplayer Pong on the Renesas SK-S7G2

A local two-player Pong game written in C for the Renesas Synergy SK-S7G2 starter kit. The application runs on ThreadX and uses the board's integrated LCD, capacitive buttons and mechanical push buttons. GUIX handles the graphical interface and touchscreen controls.

The project was developed for the Embedded Computing (CI) laboratory and demonstrates concurrent threads, periodic scheduling, finite-state machines, hardware input, inter-thread synchronization and context-switch timing on an embedded system.

**Authors:** Crihalmeanu Tudor (CI-1B), Samachis Eduard (CI-1B)

## 1. Gameplay

Two players control paddles on opposite sides of the screen and attempt to return the ball. A player scores when the opponent fails to return it. The game prepares a new serve after each point, and the first player to reach 10 points wins.

Both players use the same directional movement logic. Holding a button moves the corresponding paddle continuously; releasing it stops the movement. Holding both directions for one player produces neutral movement. The players can control their paddles simultaneously.

### Controls

| Input | Action | Hardware |
| --- | --- | --- |
| S3 | Player 1 up | CTSU TS01 / P206 |
| S1 | Player 1 down | CTSU TS00 / P204 |
| S4 | Player 2 up | GPIO P006 / IRQ11 |
| S5 | Player 2 down | GPIO P005 / IRQ10 |
| LCD touchscreen | Start, pause, resume, restart | SX8654 / IRQ9 |

The S2 capacitive slider is not used. All gameplay controls are available on the board; no external controller or computer is required to play.

### Playing the game

- The initial screen displays `LOCAL TWO-PLAYER` and `TOUCH TO START`.
- Touching the screen starts a match.
- During a serve or rally, touching the upper display area pauses the game.
- While paused, touching the upper area resumes the match; touching the lower area restarts it.
- When a player reaches 10 points, the game displays the final result. Touching the screen starts another match.

## 2. Hardware and software

| Component | Configuration |
| --- | --- |
| Development board | Renesas Synergy SK-S7G2 |
| MCU | R7FS7G27H3A01CFC, ARM Cortex-M4 with FPU |
| Core clock (ICLK) | 240 MHz |
| Flash | 4 MiB |
| Internal SRAM | 640 KiB |
| LCD | 240 × 320 pixels, native portrait, RGB565 |
| Display interface | GLCDC, double framebuffer; ILI9341 panel initialization via SCI0 SPI |
| Framebuffer dimensions | 256 × 320 pixels per buffer, including stride padding |
| LCD touch controller | SX8654, I²C channel 2, IRQ9 / P004 |
| Capacitive buttons | CTSU self-capacitance sensing, QE-generated configuration |
| Mechanical buttons | Active-low GPIO inputs with software debounce |
| RTOS | ThreadX, 100 Hz system tick |
| Graphics | GUIX |
| IDE | Renesas e² studio 2025-01 |
| Software package | Renesas Synergy SSP 2.7.0 |
| Compiler | GNU Arm Embedded 10.3-2021.10 |
| Capacitive touch configuration | QE for Capacitive Touch 4.1.0 |
| Programming and debugging | Onboard SEGGER J-Link |

The firmware is based on the Renesas GUIX Hello World project (`GUIApp`). Its existing LCD and touchscreen configuration is reused by Pong. The separate capacitive touch subsystem uses the `sf_touch_ctsuv2` framework and the tuned parameters in `qe_gen/`.

## 3. Application architecture

The application has three main ThreadX threads. The Input Thread reads the buttons, the Game Thread maintains the game state, and the Main Thread manages the display and GUIX interaction.

```mermaid
flowchart TD
    S13["S1 / S3 capacitive buttons"] --> CTSU["CTSU / QE scan result"]
    S45["S4 / S5 mechanical buttons"] --> GPIO["Active-low GPIO reads"]
    S45 -.-> IRQ["Configured IRQ10 / IRQ11 callbacks"]
    CTSU --> INPUT["Input Thread"]
    GPIO --> INPUT
    IRQ -. "Edge counters / pending bits" .-> INPUT
    INPUT -->|"PongInput / input mutex"| GAME["Game Thread"]
    TIMER["ThreadX timer - 10 ms"] -->|"Game tick semaphore"| GAME
    GAME -->|"PongRenderState / render mutex"| DISPLAY["Main / Display Thread"]
    GAME -->|"Display event flag"| DISPLAY
    DISPLAY -->|"GUIX update dispatch"| GUIX["GUIX window events and draw callback"]
    GUIX --> LCD["240 x 320 LCD"]
    TOUCH["LCD touchscreen / IRQ9"] --> GUIX
    GUIX -->|"Command queue"| GAME
```

The dotted paths represent the configured mechanical interrupt notification path; the captured hardware counters did not confirm callback execution. The solid GPIO path provides the working mechanical button input independently of those notifications.

### Thread configuration

| Thread | Symbol | Priority / threshold | Stack | Responsibility |
| --- | --- | --- | --- | --- |
| Input Thread | `input_thread` | 4 / 4 | 4096 B | CTSU scanning, GPIO reads, debounce, input publication |
| Game Thread | `game_thread` | 5 / 5 | 4096 B | Periodic game updates, commands, render publication |
| Main / Display Thread | `main_thread` | Existing generated GUIX configuration | 2048 B | GUIX initialization, input events and display updates |

In ThreadX, a lower numerical priority represents a higher scheduling priority. These are the three application responsibilities; SSP and GUIX also manage their own framework activity. The exact final Main Thread priority and preemption threshold are not recorded in the supplied architecture summary.

### Input Thread

The Input Thread starts a capacitive touch scan, obtains the button status, reads the mechanical GPIO levels and applies the debounce logic. It publishes the current four-button state as a `PongInput` snapshot protected by a mutex. Pressed and released states are both represented in the snapshot, allowing continuous movement without requiring repeated button interrupts.

```mermaid
stateDiagram-v2
    [*] --> WAIT
    WAIT --> READ: Input acquisition cycle
    READ --> FILTER: CTSU and GPIO states available
    FILTER --> PUBLISH: Button states processed
    PUBLISH --> WAIT: PongInput published
```

| State | Operation |
| --- | --- |
| `WAIT` | Waits for the next acquisition cycle. |
| `READ` | Performs CTSU scanning and reads the two GPIO inputs. |
| `FILTER` | Processes capacitive states and mechanical debounce. |
| `PUBLISH` | Writes the input snapshot under mutex protection. |

The measured input publication rate is approximately 50 Hz, based on the latest gameplay measurement. The game loop can consume the same snapshot on successive updates.

### Game Thread

The Game Thread is the only writer of `PongGameState`. It waits on a semaphore associated with the ThreadX application timer, processes touchscreen commands and the most recent player input, and advances the game engine using a fixed step of 0.010 seconds.

A render snapshot is published on every second game update, corresponding to a nominal display notification rate of 50 Hz. The Display Thread is notified using an event flag, rather than a separate frame-ready semaphore.

```mermaid
stateDiagram-v2
    [*] --> WAIT
    WAIT --> READ_INPUT: Game tick semaphore
    READ_INPUT --> UPDATE: Input and commands acquired
    UPDATE --> PUBLISH: Game state updated
    PUBLISH --> WAIT: Render publication handled
```

| State | Operation |
| --- | --- |
| `WAIT` | Blocks until the periodic timer notification. |
| `READ_INPUT` | Reads the latest input snapshot and drains pending commands. |
| `UPDATE` | Advances game state, including paddle and ball movement, collisions and scoring. |
| `PUBLISH` | Handles render publication and display notification at the configured cadence. |

### Main / Display Thread

The existing Main Thread owns the GUIX initialization and display update path. It receives notifications from the Game Thread, accesses the latest `PongRenderState` through the render mutex, and dispatches GUIX updates. The GUIX window draw callback handles drawing on the LCD. Touchscreen events are converted into commands for the Game Thread.

```mermaid
stateDiagram-v2
    [*] --> INIT
    INIT --> WAIT: GUIX initialized
    WAIT --> READ: Display event flag
    READ --> DISPATCH: Render snapshot acquired
    DISPATCH --> WAIT: GUIX update requested
```

This is a functional state diagram of the documented display path; its labels describe the operations, not independently verified C enum names.

## 4. Game engine

The game rules are separated from the embedded platform in [`src/game.c`](src/game.c) and [`src/game.h`](src/game.h). The engine is written in plain C and can be tested independently of ThreadX, GUIX and the hardware drivers.

The game state contains the information needed to update the paddles, ball, score and match mode. Only the Game Thread modifies that state. The display consumes a separate render snapshot instead of directly changing gameplay variables.

### Game state machine

```mermaid
stateDiagram-v2
    [*] --> MENU
    MENU --> SERVE: Touch to start
    SERVE --> PLAYING: Serve delay ends
    PLAYING --> SERVE: Point scored, no winner
    PLAYING --> GAME_OVER: Winning point
    SERVE --> PAUSED: Pause
    PLAYING --> PAUSED: Pause
    PAUSED --> SERVE: Resume serve or restart
    PAUSED --> PLAYING: Resume rally
    GAME_OVER --> SERVE: Touch to restart
```

| State | Description |
| --- | --- |
| `MENU` | Initial screen, waiting for a start command. |
| `SERVE` | Preparation for the next rally. |
| `PLAYING` | Active ball movement, paddle control, collisions and scoring. |
| `PAUSED` | Match suspended; the player can resume or restart. |
| `GAME_OVER` | Winning player and final score displayed. |

The state diagrams describe the application behavior recorded in the project documentation. Proposed optional transitions and unconfirmed tuning constants from the original implementation specification are not included.

## 5. Peripherals and interrupts

### Capacitive buttons

The S1 and S3 buttons use the board's CTSU peripheral with the QE-generated `config01` configuration. The Input Thread opens `g_qe_touch_instance_config01`, initiates scans, waits for the QE callback flag and obtains the button status bitmask using `dataGet`. The bitmask is translated into Player 1's directional inputs.

The tuned configuration is stored in:

- `qe_gen/qe_touch_define.h`
- `qe_gen/qe_touch_config.h`
- `qe_gen/qe_touch_config.c`
- `qe_gen/qe_touch_sample.txt` (generated API usage example)

The electrodes use TS00 and TS01, with TSCAP on P205. Their sensitivity was tuned on the actual board. The LCD touch panel is a separate input peripheral and does not provide paddle movement.

### Mechanical buttons and LCD touchscreen

S4 and S5 are read as active-low GPIO inputs. Software debounce provides stable button states. External IRQ instances are configured for the two mechanical buttons; the documented callbacks count edges and set pending bits without executing game logic.

| Interrupt / source | Pin or peripheral | Role |
| --- | --- | --- |
| IRQ9 | P004 | LCD touchscreen notification, managed by the existing touch framework |
| IRQ10 | P005 | Configured S5 (Player 2 down) interrupt |
| IRQ11 | P006 | Configured S4 (Player 2 up) interrupt |
| CTSU interrupts | CTSU | Capacitive scan processing and completion |
| ThreadX timebase | System timer | RTOS ticks and periodic game scheduling |

Mechanical GPIO input was validated in gameplay. The IRQ10 and IRQ11 diagnostic counters were both zero in the recorded experiments, so operation of their interrupt callbacks has not been demonstrated by those measurements.

## 6. Synchronization and shared data

ThreadX synchronization separates input acquisition, game updates and graphics processing. The Input and Display Threads exchange snapshots with the Game Thread, while touchscreen events enter the Game Thread through a command queue.

| Object | Type | Purpose |
| --- | --- | --- |
| `g_pong_input_mutex` | Mutex | Protects the latest `PongInput` snapshot. |
| `g_pong_render_mutex` | Mutex | Protects the latest `PongRenderState` snapshot. |
| `g_pong_game_tick` | Semaphore | Notifies the Game Thread of a periodic game tick. |
| `g_pong_command_queue` | Bounded queue | Transfers touchscreen commands to the Game Thread. |
| `g_touch_event_flags` | Event flags | Existing GUIX event group, including display and diagnostic notifications. |
| ThreadX application timer | Timer | Supplies the nominal 10 ms game update period. |
| Benchmark synchronization | Semaphore | Coordinates the Input and Game Threads in benchmark mode. |

The ownership of the main data structures is as follows:

| Data | Writer | Consumer |
| --- | --- | --- |
| `PongInput` | Input Thread | Game Thread |
| `PongGameState` | Game Thread | Game engine in the Game Thread |
| `PongRenderState` | Game Thread | Display path |
| Touchscreen commands | GUIX event handler | Game Thread |

## 7. Context-switch benchmark

The firmware contains a separate operating mode that measures the observed ThreadX context-switch latency using the existing Input Thread and Game Thread. No additional benchmark-only threads are created.

In benchmark mode, the two threads temporarily use priority and preemption threshold 5. A semaphore coordinates their execution, `tx_thread_relinquish()` yields execution between them, and the Cortex-M4 DWT `CYCCNT` counter provides the timestamps. The benchmark collects 100 samples and stores the raw measurements and calculated statistics in `g_pong_benchmark`. Normal gameplay is inactive during this experiment.

At the configured core frequency of 240 MHz, the conversion is:

$$t_{\mu s} = \frac{N_{cycles}}{240}$$

The measured interval includes scheduling and timestamp overhead and can be influenced by interrupt activity. It represents the observed context-switch latency of this benchmark, not an isolated register-save/restore cost. The exact inclusion of semaphore wake-up time is not established by the available documentation.

### Measured results

The benchmark was executed on the physical SK-S7G2 board on December 12, 2026. The completion flag was `true`, and all 100 samples were collected.

| Statistic | CPU cycles | Time (µs) |
| --- | ---: | ---: |
| Minimum | 441 | 1.8375 |
| Maximum | 474 | 1.9750 |
| Mean (reported) | 473 | 1.9708 |
| Median | 474 | 1.9750 |
| Standard deviation | 3.3511 | 0.01396 |

The measured mean is approximately 1.97 µs, which is small compared with the nominal 10 ms game update period. The low standard deviation indicates consistent timing within the recorded benchmark. Cycle averages are reported as integer values by the firmware.

## 8. Gameplay performance

The normal firmware provides lightweight runtime instrumentation through `g_pong_performance`. The following table contains the latest hardware measurements, collected during a run with 7,286 game iterations. It replaces the earlier run that contained a large timing outlier.

| Metric | Recorded result |
| --- | ---: |
| Game iterations | 7,286 |
| Nominal game update period | 10 ms |
| Mean update period | 9.9907 ms |
| Minimum update period | 9.9714 ms |
| Maximum update period | 10.0245 ms |
| Maximum absolute period deviation | 28.5875 µs |
| Reported game update frequency | 100.093 Hz |
| Missed updates (counter) | 0 |
| Minimum game logic execution time | 67 cycles / 0.279 µs |
| Maximum game logic execution time | 629 cycles / 2.621 µs |
| Reported mean game logic execution time | 67 cycles / 0.279 µs |
| Display notifications | 3,643 |
| GUIX event submissions | 3,695 |
| GUIX draw operations | 3,667 |
| Input snapshot publications | 3,642 |
| Input snapshot age measurements | 7,286 |
| Minimum input snapshot age | 8.713 µs |
| Mean input snapshot age | 4.998 ms |
| Maximum input snapshot age | 10.018 ms |
| S4 / S5 IRQ counters | 0 / 0 |
| Capacitive scans / scan errors (reported) | 7,752 / 10 |

The mean period is close to the configured 10 ms target, with no missed updates reported in this run. From the iteration count and measured period, the run duration is estimated at approximately 72.8 seconds. This corresponds to about 50 display notifications and 50 input publications per second, with approximately 50.4 GUIX draw operations per second.

These supplementary results have the following limitations:

- GUIX draw counts measure software drawing activity, not the physical LCD refresh rate or necessarily unique presented frames.
- The input timing metric describes the age of the latest input snapshot as consumed by the Game Thread. It is not physical button-to-display latency.
- The reported mean game logic time equals its minimum; the averaging implementation and mixture of active and inactive states were not independently checked. The maximum is the largest observed sample, not a proven worst-case execution time.
- The capacitive scan counters may cover a different reset interval; no error rate is inferred from them.
- The mechanical interrupt counters do not establish that the configured IRQ callbacks fired.

## 9. Memory utilization

The normal firmware linker reports:

```text
text     data     bss      dec
260204   3216     479960   743380
```

| Resource | Allocation | Available / utilization |
| --- | ---: | --- |
| Estimated flash (`text + data`) | 263,420 B (257.25 KiB) | 4 MiB / 6.28% |
| Estimated static SRAM (`data + bss`) | 483,176 B (471.85 KiB) | 640 KiB / 73.73% |
| LCD framebuffers | 327,680 B (320 KiB) | 50% of total SRAM |
| Application thread stacks | 10,240 B (10 KiB) | Included in static allocations |

Each framebuffer contains 256 × 320 pixels, including stride padding, at two bytes per pixel. The two buffers therefore account for half of the total available SRAM.

The flash and SRAM figures are estimates derived from the linker size output; exact region placement is available in the linker map. These are static allocations, not measured runtime stack high-water values.

## 10. Project files

The main project files and directories are:

| Path | Contents |
| --- | --- |
| `configuration.xml` | Synergy hardware and thread configuration |
| `.project`, `.cproject` | e² studio project metadata |
| `src/` | Application source and generated thread entry functions |
| `src/game.c`, `src/game.h` | Hardware-independent game engine |
| `src/pong_app.h` | Application configuration, including benchmark selection |
| `qe_gen/` | Generated capacitive touch configuration and sample code |
| `synergy/`, `synergy_cfg/`, `synergy_gen/` | SSP drivers and generated configuration |
| `tests/test_game.c` | Host-side game-engine tests |
| `Debug/` | Generated makefiles and firmware build outputs |
| `docs/` | Setup, architecture and measurement documentation |

## 11. Build and run

The project uses the existing e² studio `GUIApp` build configuration and the GNU Arm toolchain included with the Synergy environment.

### e² studio

1. Import the project using **File → Import → General → Existing Projects into Workspace**.
2. Select the repository directory without copying it into another workspace directory.
3. Set `PONG_CONTEXT_BENCHMARK` to `(0)` in `src/pong_app.h` for normal gameplay (the default).
4. Clean and build the project in e² studio.
5. Connect the SK-S7G2 through its DEBUG_USB connector.
6. Launch the existing `GUIApp Debug` J-Link configuration and resume execution with `F8`.

The normal build produces `Debug/GUIApp.elf` and `Debug/GUIApp.srec`.

### Command-line build

From the repository root in PowerShell, using the documented installation path:

```powershell
Set-Location Debug
$make = 'C:\Renesas\Synergy\e2studio_v2025-01_ssp_v2.7.0\eclipse\plugins\com.renesas.ide.exttools.gnumake.win32.x86_64_4.3.1.v20240909-0854\mk\make.exe'
& $make clean all
```

The path depends on the local e² studio installation. The existing generated GNU Make files are used rather than a separate build system.

### Host tests

The standalone game engine has a separate test program. With a native GCC compiler available, run from the repository root:

```powershell
gcc -std=c99 -Wall -Wextra -Wpedantic -Isrc tests/test_game.c src/game.c -o tests/test_game.exe
& .\tests\test_game.exe
```

The documented expected output is `game tests: PASS`. This is a separate host executable, not part of the target firmware. A fresh host test log was not provided with the measurement captures.

## 12. Diagnostic and measurement modes

### Input diagnostics

The debugger variable `g_pong_diagnostic_mode` enables the optional four-button diagnostic screen when set to `true`. It displays the current states of the controls using the same input initialization as the normal game.

### Context-switch measurement

The benchmark mode is selected in `src/pong_app.h`:

```c
#define PONG_CONTEXT_BENCHMARK (1)
```

After a clean build and flash, the experiment runs automatically. Suspend the target after completion and inspect `g_pong_benchmark` in **Window → Show View → Other → Debug → Expressions**. The structure includes `complete`, `valid_samples`, `samples[100]` and the cycle/time statistics.

Setting the macro back to `(0)` and rebuilding restores normal gameplay with the original thread priorities.

### Gameplay instrumentation

In normal mode, `g_pong_performance` contains the game timing, display and input counters. The debugger variable `g_pong_performance_reset_request` can be set to `true` to request a reset of the runtime statistics.

For a representative measurement, start a match, suspend execution, set the reset request, resume, play continuously and suspend again to inspect the collected values. Breakpoints and debugger interruptions during the measurement can affect timing.

## 13. Validation and documentation

The four-button diagnostic was tested on the physical board for press, hold, release and simultaneous input. The normal Pong application was played on hardware, and both the context-switch benchmark and runtime timing measurements were collected through the debugger. The reported normal firmware linked successfully.

The captured experiments establish the observed behavior for those runs. They do not establish long-term stability, runtime stack high-water usage or mechanical IRQ callback execution. The README documents the recorded implementation and results rather than the original implementation plan.

Additional project documentation:

- [`docs/setup.md`](docs/setup.md) — firmware build, flash and benchmark procedures.
- [`docs/architecture.md`](docs/architecture.md) — thread responsibilities and synchronization objects.
- [`docs/measurements.md`](docs/measurements.md) — debugger variables and instrumentation methodology. Its original unmeasured-result placeholders predate the hardware results recorded above.

## References

- [Renesas SK-S7G2 Starter Kit](https://www.renesas.com/en/design-resources/boards-kits/rtk7sks7g2s00003bu)
- [SK-S7G2 User's Manual](https://www.renesas.com/en/document/mat/s7g2-starter-kit-sk-s7g2-users-manual)
- [GUIX Hello World application project](https://www.renesas.com/en/document/apn/guix-hello-world-sk-s7g2-and-pk-s5d9-application-project)
- [Renesas Synergy Software Package (SSP)](https://www.renesas.com/en/software-tool/renesas-synergy-software-package-ssp)
- [QE for Capacitive Touch](https://www.renesas.com/en/software-tool/qe-capacitive-touch-development-assistance-tool-capacitive-touch-sensors)