#include "pong_app.h"

#include "main_thread.h"

TX_MUTEX g_pong_input_mutex;
TX_MUTEX g_pong_render_mutex;
TX_SEMAPHORE g_pong_game_tick;
TX_QUEUE g_pong_command_queue;
volatile bool g_pong_diagnostic_mode = false;
volatile uint8_t g_pong_input_bits;

static PongInput g_pong_input;
static PongRenderState g_pong_render;
static ULONG g_pong_command_storage[8];
static TX_TIMER g_pong_timer;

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
    (void) tx_timer_create(&g_pong_timer, (CHAR *) "Pong Timer", pong_timer_callback, 0,
                           1, 1, TX_AUTO_ACTIVATE);
}

void pong_publish_input(const PongInput * input)
{
    g_pong_input_bits = (uint8_t) ((input->p1_up ? 1u : 0u) |
                                   (input->p1_down ? 2u : 0u) |
                                   (input->p2_up ? 4u : 0u) |
                                   (input->p2_down ? 8u : 0u));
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
}

void pong_publish_render(const PongRenderState * render)
{
    if (TX_SUCCESS == tx_mutex_get(&g_pong_render_mutex, TX_WAIT_FOREVER))
    {
        g_pong_render = *render;
        (void) tx_mutex_put(&g_pong_render_mutex);
    }
    (void) tx_event_flags_set(&g_touch_event_flags, PONG_DISPLAY_EVENT_FLAG, TX_OR);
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
