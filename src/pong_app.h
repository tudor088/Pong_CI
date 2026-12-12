#ifndef PONG_APP_H_
#define PONG_APP_H_

#include "game.h"
#include "tx_api.h"

#define PONG_DISPLAY_EVENT_FLAG (1u << 1)

extern TX_MUTEX g_pong_input_mutex;
extern TX_MUTEX g_pong_render_mutex;
extern TX_SEMAPHORE g_pong_game_tick;
extern TX_QUEUE g_pong_command_queue;
extern volatile bool g_pong_diagnostic_mode;
extern volatile uint8_t g_pong_input_bits;

void pong_app_init(void);
void pong_publish_input(const PongInput * input);
void pong_copy_input(PongInput * input);
void pong_publish_render(const PongRenderState * render);
void pong_copy_render(PongRenderState * render);
UINT pong_send_command(PongCommand command);
UINT pong_receive_command(PongCommand * command);

#endif
