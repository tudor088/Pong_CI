# Measurements and instrumentation

No new physical-board measurements are included in the repository. The
following variables are implemented and ready for the subsequent hardware
validation stage.

## Context-switch benchmark

`g_pong_benchmark` contains:

- `complete`, `valid_samples` and `samples[100]`;
- `minimum_cycles`, `maximum_cycles`, `mean_cycles`, `median_cycles`;
- corresponding `minimum_us`, `maximum_us`, `mean_us`, `median_us`;
- `standard_deviation_cycles` and `standard_deviation_us`.

The conversion uses the configured 240 MHz CPU clock (`cycles / 240.0 = us`).
The measured interval includes semaphore wake-up, ThreadX scheduling,
`tx_thread_relinquish()`, DWT timestamp overhead and any interrupts occurring
in the interval. It is therefore a context-switch benchmark for this firmware
configuration, not an isolated CPU register-save instruction measurement.

## Gameplay instrumentation

`g_pong_performance` exposes:

| Group | Variables |
| --- | --- |
| Game logic | `game_iterations`, `game_logic_min_cycles`, `game_logic_max_cycles`, `game_logic_mean_cycles`, `game_logic_last_cycles` |
| Update timing | `update_period_min_cycles`, `update_period_max_cycles`, `update_period_mean_cycles`, `update_period_max_deviation_cycles`, `update_period_mean_us`, `update_period_max_deviation_us`, `game_update_frequency_hz`, `missed_updates` |
| Display | `display_notifications`, `guix_event_submissions`, `guix_draw_count` |
| Input | `input_publish_count`, `input_to_game_count`, `input_to_game_min_cycles`, `input_to_game_max_cycles`, `input_to_game_mean_cycles` |
| Hardware activity | `mechanical_irq_up_count`, `mechanical_irq_down_count`, `capacitive_scan_count`, `capacitive_scan_error_count` |

Set `g_pong_performance_reset_request` to `true` in the debugger to reset the
runtime counters. The Game Thread measures wrap-safe unsigned DWT differences.
The nominal game period is 10 ms and the display publication cadence is every
second game update.

## Memory/resource report

The normal link output is `text=260204`, `data=3216`, `bss=479960` bytes, for a
linker total of `743380` bytes including code and initialized data. The linker
configuration reports 4 MiB FLASH and 640 KiB internal RAM. The two GUIX frame
buffers are 256 x 320 pixels at 16 bits per pixel, or 327,680 bytes total; they
are placed in the configured RAM region. Generated thread stacks are 4096 bytes
for Input, 4096 bytes for Game and 2048 bytes for Main/Display, plus the
startup stack shown in the map file.

These figures describe the linked image. They do not prove display refresh
performance, input latency, thermal behavior or long-run stability.

## Results table

| Metric | Result |
| --- | --- |
| Context-switch latency | Not measured on hardware |
| Game update period/jitter | Not measured on hardware |
| GUIX/display dispatch and draw rate | Not measured on hardware |
| Input-to-game latency | Not measured on hardware |
| Long-run stability | Not measured on hardware |
| Memory fit | Verified by successful link; board validation still pending |
