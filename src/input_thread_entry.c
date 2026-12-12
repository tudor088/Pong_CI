#include "input_thread.h"
#include "main_thread.h"
#include "input_test.h"
#include "qe_touch_config.h"
#include "pong_app.h"

extern TX_THREAD input_thread;

volatile uint8_t g_input_test_buttons;
volatile uint32_t g_input_test_irq_up_count;
volatile uint32_t g_input_test_irq_down_count;
volatile uint32_t g_input_test_touch_scan_count;
volatile uint32_t g_input_test_touch_error_count;

static volatile uint8_t g_button_irq_pending;
#if !PONG_CONTEXT_BENCHMARK
static uint8_t g_mechanical_stable;
static uint8_t g_mechanical_last_raw;
static uint8_t g_mechanical_same_count;
#endif

#if PONG_CONTEXT_BENCHMARK
static void input_thread_benchmark_entry(void)
{
    UINT old_priority;
    UINT old_threshold;
    uint32_t sample;

    (void) tx_thread_priority_change(&input_thread, 5, &old_priority);
    (void) tx_thread_preemption_change(&input_thread, 5, &old_threshold);
    pong_dwt_start();

    for (sample = 0; sample < PONG_BENCHMARK_SAMPLE_COUNT; sample++)
    {
        (void) tx_semaphore_get(&g_pong_benchmark_go_input, TX_WAIT_FOREVER);
        g_pong_benchmark.samples[sample] = pong_dwt_now() - g_pong_benchmark_start_cycles;
        (void) tx_semaphore_put(&g_pong_benchmark_done);
        tx_thread_relinquish();
    }

    (void) tx_semaphore_get(&g_pong_benchmark_hold, TX_WAIT_FOREVER);
}
#endif

void button_up_callback(external_irq_callback_args_t * p_args)
{
    (void) p_args;
    g_input_test_irq_up_count++;
    g_button_irq_pending |= INPUT_TEST_P2_UP;
}

void button_down_callback(external_irq_callback_args_t * p_args)
{
    (void) p_args;
    g_input_test_irq_down_count++;
    g_button_irq_pending |= INPUT_TEST_P2_DOWN;
}

#if !PONG_CONTEXT_BENCHMARK
static uint8_t read_mechanical_buttons(void)
{
    ioport_level_t level;
    uint8_t raw_state = 0;

    if (SSP_SUCCESS == g_ioport.p_api->pinRead(IOPORT_PORT_00_PIN_06, &level) &&
        IOPORT_LEVEL_LOW == level)
    {
        raw_state |= INPUT_TEST_P2_UP;
    }

    if (SSP_SUCCESS == g_ioport.p_api->pinRead(IOPORT_PORT_00_PIN_05, &level) &&
        IOPORT_LEVEL_LOW == level)
    {
        raw_state |= INPUT_TEST_P2_DOWN;
    }

    if (raw_state == g_mechanical_last_raw)
    {
        if (g_mechanical_same_count < 2u)
        {
            g_mechanical_same_count++;
        }
    }
    else
    {
        g_mechanical_last_raw = raw_state;
        g_mechanical_same_count = 0;
    }

    if (g_mechanical_same_count >= 2u)
    {
        g_mechanical_stable = raw_state;
    }

    return (uint8_t) (g_mechanical_stable &
                      (INPUT_TEST_P2_UP | INPUT_TEST_P2_DOWN));
}

static uint8_t read_capacitive_buttons(void)
{
    uint64_t button_status = 0;
    uint8_t state = (uint8_t) (g_input_test_buttons &
                               (INPUT_TEST_P1_UP | INPUT_TEST_P1_DOWN));

    if (0 != g_qe_touch_flag)
    {
        g_qe_touch_flag = 0;
        g_input_test_touch_scan_count++;

        if (SSP_SUCCESS == g_qe_touch_instance_config01.p_api->dataGet(
                g_qe_touch_instance_config01.p_ctrl, &button_status, NULL, NULL))
        {
            /* dataGet returns the current button state, including releases. */
            state = 0;
            if (0 != (button_status & (1ULL << 0)))
            {
                state |= INPUT_TEST_P1_UP;
            }
            if (0 != (button_status & (1ULL << 1)))
            {
                state |= INPUT_TEST_P1_DOWN;
            }
        }
        else
        {
            g_input_test_touch_error_count++;
        }
    }

    return state;
}
#endif

/* Input Thread entry function */
void input_thread_entry(void)
{
#if PONG_CONTEXT_BENCHMARK
    input_thread_benchmark_entry();
    return;
#else
    ssp_err_t err;
    uint8_t capacitive_state = 0;
    PongInput input;

    err = g_qe_touch_instance_config01.p_api->open(
            g_qe_touch_instance_config01.p_ctrl,
            g_qe_touch_instance_config01.p_cfg);
    if (SSP_SUCCESS != err)
    {
        g_input_test_touch_error_count++;
    }

    while (1)
    {
        if (SSP_SUCCESS == err)
        {
            if (SSP_SUCCESS == g_qe_touch_instance_config01.p_api->scanStart(
                    g_qe_touch_instance_config01.p_ctrl))
            {
                uint8_t wait_count = 0;
                while (0 == g_qe_touch_flag && wait_count < 2u)
                {
                    tx_thread_sleep(1);
                    wait_count++;
                }
            }
            else
            {
                g_input_test_touch_error_count++;
            }

            capacitive_state = read_capacitive_buttons();
        }

        g_input_test_buttons = (uint8_t) (capacitive_state | read_mechanical_buttons());
        /* Physical capacitive controls are intentionally crossed for Player 1:
           S3 is up and S1 is down. */
        input.p1_up = 0 != (g_input_test_buttons & INPUT_TEST_P1_DOWN);
        input.p1_down = 0 != (g_input_test_buttons & INPUT_TEST_P1_UP);
        input.p2_up = 0 != (g_input_test_buttons & INPUT_TEST_P2_UP);
        input.p2_down = 0 != (g_input_test_buttons & INPUT_TEST_P2_DOWN);
        pong_publish_input(&input);
        g_pong_performance.mechanical_irq_up_count = g_input_test_irq_up_count;
        g_pong_performance.mechanical_irq_down_count = g_input_test_irq_down_count;
        g_pong_performance.capacitive_scan_count = g_input_test_touch_scan_count;
        g_pong_performance.capacitive_scan_error_count = g_input_test_touch_error_count;
        (void) g_button_irq_pending;
        if (g_pong_diagnostic_mode)
        {
            (void) tx_event_flags_set(&g_touch_event_flags, INPUT_TEST_DISPLAY_FLAG, TX_OR);
        }
        tx_thread_sleep(1);
    }
#endif
}
