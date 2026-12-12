#ifndef PONG_GAME_H_
#define PONG_GAME_H_

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    PONG_MODE_MENU = 0,
    PONG_MODE_SERVE,
    PONG_MODE_PLAYING,
    PONG_MODE_PAUSED,
    PONG_MODE_GAME_OVER
} PongGameMode;

typedef enum
{
    PONG_COMMAND_START = 1,
    PONG_COMMAND_PAUSE,
    PONG_COMMAND_RESUME,
    PONG_COMMAND_RESTART,
    PONG_COMMAND_MENU
} PongCommand;

typedef struct
{
    bool p1_up;
    bool p1_down;
    bool p2_up;
    bool p2_down;
} PongInput;

typedef struct
{
    float ball_x;
    float ball_y;
    float ball_vx;
    float ball_vy;
    float paddle1_y;
    float paddle2_y;
    uint8_t score1;
    uint8_t score2;
    uint8_t winner;
    PongGameMode mode;
    PongGameMode resume_mode;
    float serve_remaining;
    uint32_t sequence;
} PongGameState;

typedef struct
{
    int16_t ball_x;
    int16_t ball_y;
    int16_t paddle1_y;
    int16_t paddle2_y;
    uint8_t score1;
    uint8_t score2;
    uint8_t winner;
    PongGameMode mode;
    uint32_t sequence;
} PongRenderState;

void pong_game_init(PongGameState * game);
void pong_game_command(PongGameState * game, PongCommand command);
void pong_game_step(PongGameState * game, const PongInput * input, float dt);
void pong_game_make_render_state(const PongGameState * game, PongRenderState * render);

#endif
