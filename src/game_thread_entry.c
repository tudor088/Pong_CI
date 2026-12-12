#include "game_thread.h"
#include "game.h"
#include "pong_app.h"

extern TX_THREAD game_thread;

typedef enum
{
    PONG_GAME_FSM_WAIT = 0,
    PONG_GAME_FSM_READ_INPUT,
    PONG_GAME_FSM_UPDATE,
    PONG_GAME_FSM_PUBLISH
} PongGameThreadState;

#if PONG_CONTEXT_BENCHMARK
static void game_thread_benchmark_entry(void)
{
    UINT old_priority;
    UINT old_threshold;
    uint32_t sample;

    pong_benchmark_stop_game_timer();
    (void) tx_thread_priority_change(&game_thread, 5, &old_priority);
    (void) tx_thread_preemption_change(&game_thread, 5, &old_threshold);
    g_pong_benchmark.complete = false;
    g_pong_benchmark.valid_samples = 0;
    pong_dwt_start();

    for (sample = 0; sample < PONG_BENCHMARK_SAMPLE_COUNT; sample++)
    {
        (void) tx_semaphore_put(&g_pong_benchmark_go_input);
        g_pong_benchmark_start_cycles = pong_dwt_now();
        tx_thread_relinquish();
        (void) tx_semaphore_get(&g_pong_benchmark_done, TX_WAIT_FOREVER);
    }

    pong_benchmark_calculate_statistics();
    (void) tx_semaphore_get(&g_pong_benchmark_hold, TX_WAIT_FOREVER);
}
#endif

/* Game Thread entry function */
void game_thread_entry(void)
{
#if PONG_CONTEXT_BENCHMARK
    game_thread_benchmark_entry();
    return;
#else
    PongGameState game;
    PongRenderState render;
    PongInput input;
    PongCommand command;
    PongGameThreadState state = PONG_GAME_FSM_WAIT;
    uint8_t display_divider = 0;
    uint32_t last_update_cycle = 0;
    uint32_t logic_start;
    uint32_t logic_elapsed;
    uint32_t update_period;
    uint32_t deviation;

    pong_dwt_start();

    pong_game_init(&game);
    pong_game_make_render_state(&game, &render);
    pong_publish_render(&render);

    for (;;)
    {
        switch (state)
        {
            case PONG_GAME_FSM_WAIT:
                (void) tx_semaphore_get(&g_pong_game_tick, TX_WAIT_FOREVER);
                if (g_pong_performance_reset_request)
                {
                    pong_performance_reset();
                    g_pong_performance_reset_request = false;
                    last_update_cycle = 0;
                }
                if (0u != last_update_cycle)
                {
                    update_period = pong_dwt_now() - last_update_cycle;
                    g_pong_performance.update_period_min_cycles =
                        update_period < g_pong_performance.update_period_min_cycles ?
                        update_period : g_pong_performance.update_period_min_cycles;
                    g_pong_performance.update_period_max_cycles =
                        update_period > g_pong_performance.update_period_max_cycles ?
                        update_period : g_pong_performance.update_period_max_cycles;
                    g_pong_performance.update_period_mean_cycles =
                        (uint32_t) ((((uint64_t) g_pong_performance.update_period_mean_cycles *
                                      g_pong_performance.game_iterations) + update_period) /
                                     (g_pong_performance.game_iterations + 1u));
                    deviation = update_period > 2400000u ? update_period - 2400000u : 2400000u - update_period;
                    if (deviation > g_pong_performance.update_period_max_deviation_cycles)
                    {
                        g_pong_performance.update_period_max_deviation_cycles = deviation;
                    }
                    if (update_period > 3600000u)
                    {
                        g_pong_performance.missed_updates++;
                    }
                    g_pong_performance.update_period_mean_us =
                        (float) g_pong_performance.update_period_mean_cycles / 240.0f;
                    g_pong_performance.update_period_max_deviation_us =
                        (float) g_pong_performance.update_period_max_deviation_cycles / 240.0f;
                    if (g_pong_performance.update_period_mean_cycles > 0u)
                    {
                        g_pong_performance.game_update_frequency_hz =
                            240000000.0f / (float) g_pong_performance.update_period_mean_cycles;
                    }
                }
                last_update_cycle = pong_dwt_now();
                state = PONG_GAME_FSM_READ_INPUT;
                break;

            case PONG_GAME_FSM_READ_INPUT:
                while (TX_SUCCESS == pong_receive_command(&command))
                {
                    pong_game_command(&game, command);
                }
                pong_copy_input(&input);
                state = PONG_GAME_FSM_UPDATE;
                break;

            case PONG_GAME_FSM_UPDATE:
                logic_start = pong_dwt_now();
                pong_game_step(&game, &input, 0.010f);
                logic_elapsed = pong_dwt_now() - logic_start;
                g_pong_performance.game_iterations++;
                g_pong_performance.game_logic_last_cycles = logic_elapsed;
                if (logic_elapsed < g_pong_performance.game_logic_min_cycles)
                {
                    g_pong_performance.game_logic_min_cycles = logic_elapsed;
                }
                if (logic_elapsed > g_pong_performance.game_logic_max_cycles)
                {
                    g_pong_performance.game_logic_max_cycles = logic_elapsed;
                }
                g_pong_performance.game_logic_mean_cycles =
                    (uint32_t) ((((uint64_t) g_pong_performance.game_logic_mean_cycles *
                                  (g_pong_performance.game_iterations - 1u)) + logic_elapsed) /
                                 g_pong_performance.game_iterations);
                state = PONG_GAME_FSM_PUBLISH;
                break;

            case PONG_GAME_FSM_PUBLISH:
                display_divider++;
                if (display_divider >= 2u)
                {
                    display_divider = 0;
                    pong_game_make_render_state(&game, &render);
                    pong_publish_render(&render);
                }
                state = PONG_GAME_FSM_WAIT;
                break;

            default:
                state = PONG_GAME_FSM_WAIT;
                break;
        }
    }
#endif
}
