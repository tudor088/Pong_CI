#include "pong_app.h"

#include "main_thread.h"
#include "input_thread.h"
#include "game_thread.h"

#include <limits.h>

TX_MUTEX g_pong_input_mutex;
TX_MUTEX g_pong_render_mutex;
TX_SEMAPHORE g_pong_game_tick;
TX_QUEUE g_pong_command_queue;
volatile bool g_pong_diagnostic_mode = false;
volatile uint8_t g_pong_input_bits;
volatile PongBenchmarkResults g_pong_benchmark;
volatile PongPerformanceStats g_pong_performance;
volatile bool g_pong_performance_reset_request;
volatile uint32_t g_pong_benchmark_start_cycles;
volatile uint32_t g_pong_input_publish_cycle;
TX_SEMAPHORE g_pong_benchmark_go_input;
TX_SEMAPHORE g_pong_benchmark_done;
TX_SEMAPHORE g_pong_benchmark_hold;

static PongInput g_pong_input;
static PongRenderState g_pong_render;
static ULONG g_pong_command_storage[8];
static TX_TIMER g_pong_timer;

static float pong_sqrt(float value)
{
    float estimate = value > 1.0f ? value : 1.0f;
    uint8_t iteration;

    for (iteration = 0; iteration < 8u; iteration++)
    {
        estimate = 0.5f * (estimate + (value / estimate));
    }
    return estimate;
}

static void pong_timer_callback(ULONG input)
{
    SSP_PARAMETER_NOT_USED(input);
    (void) tx_semaphore_ceiling_put(&g_pong_game_tick, 1);
}

void pong_app_init(void)
{
    (void) tx_mutex_create(&g_pong_input_mutex, (CHAR *) "Pong Input Mutex", TX_NO_INHERIT);
    (void) tx_mutex_create(&g_pong_render_mutex, (CHAR *) "Pong Render Mutex", TX_NO_INHERIT);
    (void) tx_semaphore_create(&g_pong_game_tick, (CHAR *) "Pong Game Tick", 0);
    (void) tx_queue_create(&g_pong_command_queue, (CHAR *) "Pong Commands", TX_1_ULONG,
                           g_pong_command_storage, sizeof(g_pong_command_storage));
    (void) tx_semaphore_create(&g_pong_benchmark_go_input, (CHAR *) "Benchmark Go Input", 0);
    (void) tx_semaphore_create(&g_pong_benchmark_done, (CHAR *) "Benchmark Done", 0);
    (void) tx_semaphore_create(&g_pong_benchmark_hold, (CHAR *) "Benchmark Hold", 0);
    (void) tx_timer_create(&g_pong_timer, (CHAR *) "Pong Timer", pong_timer_callback, 0,
                           1, 1, TX_AUTO_ACTIVATE);
    pong_performance_reset();
}

void pong_publish_input(const PongInput * input)
{
    g_pong_input_bits = (uint8_t) ((input->p1_up ? 1u : 0u) |
                                   (input->p1_down ? 2u : 0u) |
                                   (input->p2_up ? 4u : 0u) |
                                   (input->p2_down ? 8u : 0u));
    g_pong_performance.input_publish_count++;
    if (0u != (DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk))
    {
        g_pong_input_publish_cycle = DWT->CYCCNT;
    }
    if (TX_SUCCESS == tx_mutex_get(&g_pong_input_mutex, TX_WAIT_FOREVER))
    {
        g_pong_input = *input;
        (void) tx_mutex_put(&g_pong_input_mutex);
    }
}

void pong_copy_input(PongInput * input)
{
    if (TX_SUCCESS == tx_mutex_get(&g_pong_input_mutex, TX_WAIT_FOREVER))
    {
        *input = g_pong_input;
        (void) tx_mutex_put(&g_pong_input_mutex);
    }
    if ((0u != g_pong_input_publish_cycle) &&
        (0u != (DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk)))
    {
        uint32_t elapsed = DWT->CYCCNT - g_pong_input_publish_cycle;
        g_pong_performance.input_to_game_count++;
        if (elapsed < g_pong_performance.input_to_game_min_cycles)
        {
            g_pong_performance.input_to_game_min_cycles = elapsed;
        }
        if (elapsed > g_pong_performance.input_to_game_max_cycles)
        {
            g_pong_performance.input_to_game_max_cycles = elapsed;
        }
        g_pong_performance.input_to_game_mean_cycles =
            (uint32_t) ((((uint64_t) g_pong_performance.input_to_game_mean_cycles *
                          (g_pong_performance.input_to_game_count - 1u)) + elapsed) /
                         g_pong_performance.input_to_game_count);
    }
}

void pong_publish_render(const PongRenderState * render)
{
    if (TX_SUCCESS == tx_mutex_get(&g_pong_render_mutex, TX_WAIT_FOREVER))
    {
        g_pong_render = *render;
        (void) tx_mutex_put(&g_pong_render_mutex);
    }
    (void) tx_event_flags_set(&g_touch_event_flags, PONG_DISPLAY_EVENT_FLAG, TX_OR);
    g_pong_performance.display_notifications++;
}

void pong_dwt_start(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0u;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t pong_dwt_now(void)
{
    return DWT->CYCCNT;
}

void pong_performance_reset(void)
{
    g_pong_performance = (PongPerformanceStats) {0};
    g_pong_performance.game_logic_min_cycles = UINT_MAX;
    g_pong_performance.update_period_min_cycles = UINT_MAX;
    g_pong_performance.input_to_game_min_cycles = UINT_MAX;
}

void pong_benchmark_calculate_statistics(void)
{
    uint32_t sorted[PONG_BENCHMARK_SAMPLE_COUNT];
    uint64_t sum = 0;
    float variance = 0.0f;
    uint32_t i;

    for (i = 0; i < PONG_BENCHMARK_SAMPLE_COUNT; i++)
    {
        sorted[i] = g_pong_benchmark.samples[i];
        sum += sorted[i];
    }
    for (i = 1; i < PONG_BENCHMARK_SAMPLE_COUNT; i++)
    {
        uint32_t value = sorted[i];
        uint32_t j = i;
        while ((j > 0u) && (sorted[j - 1u] > value))
        {
            sorted[j] = sorted[j - 1u];
            j--;
        }
        sorted[j] = value;
    }

    g_pong_benchmark.valid_samples = PONG_BENCHMARK_SAMPLE_COUNT;
    g_pong_benchmark.minimum_cycles = sorted[0];
    g_pong_benchmark.maximum_cycles = sorted[PONG_BENCHMARK_SAMPLE_COUNT - 1u];
    g_pong_benchmark.mean_cycles = (uint32_t) (sum / PONG_BENCHMARK_SAMPLE_COUNT);
    g_pong_benchmark.median_cycles = (sorted[49] + sorted[50]) / 2u;

    for (i = 0; i < PONG_BENCHMARK_SAMPLE_COUNT; i++)
    {
        float difference = (float) sorted[i] - (float) g_pong_benchmark.mean_cycles;
        variance += difference * difference;
    }
    g_pong_benchmark.standard_deviation_cycles =
        pong_sqrt(variance / (float) PONG_BENCHMARK_SAMPLE_COUNT);
    g_pong_benchmark.minimum_us = (float) g_pong_benchmark.minimum_cycles / 240.0f;
    g_pong_benchmark.maximum_us = (float) g_pong_benchmark.maximum_cycles / 240.0f;
    g_pong_benchmark.mean_us = (float) g_pong_benchmark.mean_cycles / 240.0f;
    g_pong_benchmark.median_us = (float) g_pong_benchmark.median_cycles / 240.0f;
    g_pong_benchmark.standard_deviation_us =
        g_pong_benchmark.standard_deviation_cycles / 240.0f;
    g_pong_benchmark.complete = true;
}

void pong_benchmark_stop_game_timer(void)
{
    (void) tx_timer_deactivate(&g_pong_timer);
}

void pong_copy_render(PongRenderState * render)
{
    if (TX_SUCCESS == tx_mutex_get(&g_pong_render_mutex, TX_WAIT_FOREVER))
    {
        *render = g_pong_render;
        (void) tx_mutex_put(&g_pong_render_mutex);
    }
}

UINT pong_send_command(PongCommand command)
{
    ULONG message = (ULONG) command;
    return tx_queue_send(&g_pong_command_queue, &message, TX_NO_WAIT);
}

UINT pong_receive_command(PongCommand * command)
{
    ULONG message;
    UINT status = tx_queue_receive(&g_pong_command_queue, &message, TX_NO_WAIT);
    if (TX_SUCCESS == status)
    {
        *command = (PongCommand) message;
    }
    return status;
}
