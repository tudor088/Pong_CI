#include <assert.h>
#include <stdio.h>

#include "game.h"

static void advance_to_playing(PongGameState * game)
{
    PongInput input = { false, false, false, false };
    pong_game_command(game, PONG_COMMAND_START);
    pong_game_step(game, &input, 1.0f);
    assert(PONG_MODE_PLAYING == game->mode);
}

static void test_initial_state_and_start(void)
{
    PongGameState game;
    pong_game_init(&game);
    assert(PONG_MODE_MENU == game.mode);
    assert(0u == game.score1);
    assert(0u == game.score2);

    pong_game_command(&game, PONG_COMMAND_START);
    assert(PONG_MODE_SERVE == game.mode);
    assert(0u == game.score1);
    assert(0u == game.score2);
}

static void test_paddle_movement_and_neutral_input(void)
{
    PongGameState game;
    PongInput input = { false, false, false, false };
    float initial_y;

    pong_game_init(&game);
    advance_to_playing(&game);
    initial_y = game.paddle1_y;

    input.p1_up = true;
    input.p2_down = true;
    pong_game_step(&game, &input, 0.1f);
    assert(game.paddle1_y < initial_y);
    assert(game.paddle2_y > initial_y);

    input.p1_up = false;
    input.p1_down = true;
    input.p2_down = true;
    input.p2_up = true;
    initial_y = game.paddle2_y;
    pong_game_step(&game, &input, 0.1f);
    assert(game.paddle2_y == initial_y);

    input.p1_down = false;
    input.p1_up = true;
    pong_game_step(&game, &input, 5.0f);
    assert(game.paddle1_y >= 52.0f);
    input.p1_up = false;
    input.p1_down = true;
    pong_game_step(&game, &input, 5.0f);
    assert(game.paddle1_y <= 270.0f);
}

static void test_wall_and_paddle_collisions(void)
{
    PongGameState game;
    PongInput input = { false, false, false, false };

    pong_game_init(&game);
    advance_to_playing(&game);

    game.ball_y = 56.0f;
    game.ball_vy = -100.0f;
    pong_game_step(&game, &input, 0.1f);
    assert(game.ball_vy > 0.0f);

    game.ball_x = 20.0f;
    game.ball_y = game.paddle1_y + 20.0f;
    game.ball_vx = -100.0f;
    pong_game_step(&game, &input, 0.1f);
    assert(game.ball_vx > 0.0f);
}

static void test_scoring_and_pause(void)
{
    PongGameState game;
    PongInput input = { false, false, false, false };

    pong_game_init(&game);
    advance_to_playing(&game);

    pong_game_command(&game, PONG_COMMAND_PAUSE);
    assert(PONG_MODE_PAUSED == game.mode);
    pong_game_step(&game, &input, 1.0f);
    assert(PONG_MODE_PAUSED == game.mode);
    pong_game_command(&game, PONG_COMMAND_RESUME);
    assert(PONG_MODE_PLAYING == game.mode);

    game.ball_x = -2.0f;
    game.ball_vx = -100.0f;
    pong_game_step(&game, &input, 0.1f);
    assert(1u == game.score2);
    assert(PONG_MODE_SERVE == game.mode);
}

int main(void)
{
    test_initial_state_and_start();
    test_paddle_movement_and_neutral_input();
    test_wall_and_paddle_collisions();
    test_scoring_and_pause();
    puts("game tests: PASS");
    return 0;
}
