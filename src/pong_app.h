#ifndef PONG_APP_H_
#define PONG_APP_H_

#include "game.h"
#include "tx_api.h"

#ifndef PONG_CONTEXT_BENCHMARK
#define PONG_CONTEXT_BENCHMARK (0)
#endif

#define PONG_BENCHMARK_SAMPLE_COUNT (100u)
#define PONG_DISPLAY_EVENT_FLAG (1u << 1)

typedef struct
{
    volatile bool complete;
    volatile uint32_t valid_samples;
    volatile uint32_t samples[PONG_BENCHMARK_SAMPLE_COUNT];
    volatile uint32_t minimum_cycles;
    volatile uint32_t maximum_cycles;
    volatile uint32_t mean_cycles;
    volatile uint32_t median_cycles;
    volatile float standard_deviation_cycles;
    volatile float minimum_us;
    volatile float maximum_us;
    volatile float mean_us;
    volatile float median_us;
    volatile float standard_deviation_us;
} PongBenchmarkResults;

typedef struct
{
    volatile uint32_t game_iterations;
    volatile uint32_t game_logic_min_cycles;
    volatile uint32_t game_logic_max_cycles;
    volatile uint32_t game_logic_mean_cycles;
    volatile uint32_t game_logic_last_cycles;
    volatile uint32_t update_period_min_cycles;
    volatile uint32_t update_period_max_cycles;
    volatile uint32_t update_period_mean_cycles;
    volatile uint32_t update_period_max_deviation_cycles;
    volatile float game_update_frequency_hz;
    volatile float update_period_mean_us;
    volatile float update_period_max_deviation_us;
    volatile uint32_t missed_updates;
    volatile uint32_t display_notifications;
    volatile uint32_t guix_event_submissions;
    volatile uint32_t guix_draw_count;
    volatile uint32_t input_publish_count;
    volatile uint32_t input_to_game_count;
    volatile uint32_t input_to_game_min_cycles;
    volatile uint32_t input_to_game_max_cycles;
    volatile uint32_t input_to_game_mean_cycles;
    volatile uint32_t mechanical_irq_up_count;
    volatile uint32_t mechanical_irq_down_count;
    volatile uint32_t capacitive_scan_count;
    volatile uint32_t capacitive_scan_error_count;
} PongPerformanceStats;

extern TX_MUTEX g_pong_input_mutex;
extern TX_MUTEX g_pong_render_mutex;
extern TX_SEMAPHORE g_pong_game_tick;
extern TX_QUEUE g_pong_command_queue;
extern volatile bool g_pong_diagnostic_mode;
extern volatile uint8_t g_pong_input_bits;
extern volatile PongBenchmarkResults g_pong_benchmark;
extern volatile PongPerformanceStats g_pong_performance;
extern volatile bool g_pong_performance_reset_request;
extern volatile uint32_t g_pong_benchmark_start_cycles;
extern volatile uint32_t g_pong_input_publish_cycle;
extern TX_SEMAPHORE g_pong_benchmark_go_input;
extern TX_SEMAPHORE g_pong_benchmark_done;
extern TX_SEMAPHORE g_pong_benchmark_hold;

void pong_app_init(void);
void pong_publish_input(const PongInput * input);
void pong_copy_input(PongInput * input);
void pong_publish_render(const PongRenderState * render);
void pong_copy_render(PongRenderState * render);
UINT pong_send_command(PongCommand command);
UINT pong_receive_command(PongCommand * command);
void pong_dwt_start(void);
uint32_t pong_dwt_now(void);
void pong_performance_reset(void);
void pong_benchmark_calculate_statistics(void);
void pong_benchmark_stop_game_timer(void);

#endif
