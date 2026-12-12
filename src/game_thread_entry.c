#include "game_thread.h"
#include "game.h"
#include "pong_app.h"

typedef enum
{
    PONG_GAME_FSM_WAIT = 0,
    PONG_GAME_FSM_READ_INPUT,
    PONG_GAME_FSM_UPDATE,
    PONG_GAME_FSM_PUBLISH
} PongGameThreadState;

/* Game Thread entry function */
void game_thread_entry(void)
{
    PongGameState game;
    PongRenderState render;
    PongInput input;
    PongCommand command;
    PongGameThreadState state = PONG_GAME_FSM_WAIT;
    uint8_t display_divider = 0;

    pong_game_init(&game);
    pong_game_make_render_state(&game, &render);
    pong_publish_render(&render);

    for (;;)
    {
        switch (state)
        {
            case PONG_GAME_FSM_WAIT:
                (void) tx_semaphore_get(&g_pong_game_tick, TX_WAIT_FOREVER);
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
                pong_game_step(&game, &input, 0.010f);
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
}
