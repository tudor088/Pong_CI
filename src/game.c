#include "game.h"

#define PONG_WIDTH                 240.0f
#define PONG_PLAY_TOP               52.0f
#define PONG_PLAY_BOTTOM           310.0f
#define PONG_PADDLE_X1              10.0f
#define PONG_PADDLE_X2             224.0f
#define PONG_PADDLE_WIDTH            6.0f
#define PONG_PADDLE_HEIGHT          40.0f
#define PONG_BALL_RADIUS             3.0f
#define PONG_CENTER_X              120.0f
#define PONG_CENTER_Y              181.0f
#define PONG_PADDLE_SPEED          160.0f
#define PONG_INITIAL_SPEED         105.0f
#define PONG_MAX_SPEED             220.0f
#define PONG_SERVE_DELAY             0.75f
#define PONG_WINNING_SCORE          10u

static float clamp_float(float value, float minimum, float maximum)
{
    if (value < minimum)
    {
        return minimum;
    }
    if (value > maximum)
    {
        return maximum;
    }
    return value;
}

static void reset_ball(PongGameState * game, float direction)
{
    game->ball_x = PONG_CENTER_X;
    game->ball_y = PONG_CENTER_Y;
    game->ball_vx = direction * PONG_INITIAL_SPEED;
    game->ball_vy = 35.0f;
    game->serve_remaining = PONG_SERVE_DELAY;
}

static void reset_match(PongGameState * game)
{
    game->score1 = 0;
    game->score2 = 0;
    game->winner = 0;
    game->paddle1_y = PONG_CENTER_Y - (PONG_PADDLE_HEIGHT * 0.5f);
    game->paddle2_y = game->paddle1_y;
    game->mode = PONG_MODE_SERVE;
    game->resume_mode = PONG_MODE_SERVE;
    reset_ball(game, 1.0f);
}

void pong_game_init(PongGameState * game)
{
    game->ball_x = PONG_CENTER_X;
    game->ball_y = PONG_CENTER_Y;
    game->ball_vx = 0.0f;
    game->ball_vy = 0.0f;
    game->paddle1_y = PONG_CENTER_Y - (PONG_PADDLE_HEIGHT * 0.5f);
    game->paddle2_y = game->paddle1_y;
    game->score1 = 0;
    game->score2 = 0;
    game->winner = 0;
    game->mode = PONG_MODE_MENU;
    game->resume_mode = PONG_MODE_MENU;
    game->serve_remaining = 0.0f;
    game->sequence = 0;
}

void pong_game_command(PongGameState * game, PongCommand command)
{
    switch (command)
    {
        case PONG_COMMAND_START:
            if ((PONG_MODE_MENU == game->mode) || (PONG_MODE_GAME_OVER == game->mode))
            {
                reset_match(game);
            }
            break;

        case PONG_COMMAND_RESTART:
            reset_match(game);
            break;

        case PONG_COMMAND_PAUSE:
            if ((PONG_MODE_SERVE == game->mode) || (PONG_MODE_PLAYING == game->mode))
            {
                game->resume_mode = game->mode;
                game->mode = PONG_MODE_PAUSED;
            }
            break;

        case PONG_COMMAND_RESUME:
            if (PONG_MODE_PAUSED == game->mode)
            {
                game->mode = game->resume_mode;
            }
            break;

        case PONG_COMMAND_MENU:
            game->mode = PONG_MODE_MENU;
            game->winner = 0;
            break;

        default:
            break;
    }
}

static void move_paddles(PongGameState * game, const PongInput * input, float dt)
{
    int direction1 = 0;
    int direction2 = 0;
    float maximum_y = PONG_PLAY_BOTTOM - PONG_PADDLE_HEIGHT;

    if (input->p1_up && !input->p1_down)
    {
        direction1 = -1;
    }
    else if (input->p1_down && !input->p1_up)
    {
        direction1 = 1;
    }

    if (input->p2_up && !input->p2_down)
    {
        direction2 = -1;
    }
    else if (input->p2_down && !input->p2_up)
    {
        direction2 = 1;
    }

    game->paddle1_y = clamp_float(game->paddle1_y + ((float) direction1 * PONG_PADDLE_SPEED * dt),
                                  PONG_PLAY_TOP, maximum_y);
    game->paddle2_y = clamp_float(game->paddle2_y + ((float) direction2 * PONG_PADDLE_SPEED * dt),
                                  PONG_PLAY_TOP, maximum_y);
}

static void paddle_bounce(PongGameState * game, float paddle_y, float direction)
{
    float offset = (game->ball_y - (paddle_y + (PONG_PADDLE_HEIGHT * 0.5f))) /
                   (PONG_PADDLE_HEIGHT * 0.5f);
    float speed = game->ball_vx < 0.0f ? -game->ball_vx : game->ball_vx;
    float vertical_factor;

    offset = clamp_float(offset, -1.0f, 1.0f);
    speed += 4.0f;
    if (speed > PONG_MAX_SPEED)
    {
        speed = PONG_MAX_SPEED;
    }
    vertical_factor = offset * 0.85f;
    game->ball_vx = direction * speed * (1.0f - (0.25f * (offset < 0.0f ? -offset : offset)));
    game->ball_vy = speed * vertical_factor;
}

static void score_point(PongGameState * game, uint8_t player)
{
    if (1u == player)
    {
        game->score1++;
    }
    else
    {
        game->score2++;
    }

    if (game->score1 >= PONG_WINNING_SCORE)
    {
        game->winner = 1;
        game->mode = PONG_MODE_GAME_OVER;
    }
    else if (game->score2 >= PONG_WINNING_SCORE)
    {
        game->winner = 2;
        game->mode = PONG_MODE_GAME_OVER;
    }
    else
    {
        game->mode = PONG_MODE_SERVE;
        reset_ball(game, (1u == player) ? -1.0f : 1.0f);
    }
}

void pong_game_step(PongGameState * game, const PongInput * input, float dt)
{
    float next_x;
    float next_y;

    if ((PONG_MODE_MENU == game->mode) || (PONG_MODE_GAME_OVER == game->mode) ||
        (PONG_MODE_PAUSED == game->mode))
    {
        return;
    }

    move_paddles(game, input, dt);

    if (PONG_MODE_SERVE == game->mode)
    {
        game->serve_remaining -= dt;
        if (game->serve_remaining <= 0.0f)
        {
            game->mode = PONG_MODE_PLAYING;
        }
        game->sequence++;
        return;
    }

    next_x = game->ball_x + (game->ball_vx * dt);
    next_y = game->ball_y + (game->ball_vy * dt);

    if ((next_y - PONG_BALL_RADIUS) <= PONG_PLAY_TOP)
    {
        next_y = PONG_PLAY_TOP + PONG_BALL_RADIUS;
        game->ball_vy = game->ball_vy < 0.0f ? -game->ball_vy : game->ball_vy;
    }
    else if ((next_y + PONG_BALL_RADIUS) >= PONG_PLAY_BOTTOM)
    {
        next_y = PONG_PLAY_BOTTOM - PONG_BALL_RADIUS;
        game->ball_vy = game->ball_vy > 0.0f ? -game->ball_vy : game->ball_vy;
    }

    if ((game->ball_vx < 0.0f) && (next_x - PONG_BALL_RADIUS <= PONG_PADDLE_X1 + PONG_PADDLE_WIDTH) &&
        (game->ball_x - PONG_BALL_RADIUS > PONG_PADDLE_X1 + PONG_PADDLE_WIDTH) &&
        (next_y >= game->paddle1_y - PONG_BALL_RADIUS) &&
        (next_y <= game->paddle1_y + PONG_PADDLE_HEIGHT + PONG_BALL_RADIUS))
    {
        next_x = PONG_PADDLE_X1 + PONG_PADDLE_WIDTH + PONG_BALL_RADIUS;
        paddle_bounce(game, game->paddle1_y, 1.0f);
    }
    else if ((game->ball_vx > 0.0f) && (next_x + PONG_BALL_RADIUS >= PONG_PADDLE_X2) &&
             (game->ball_x + PONG_BALL_RADIUS < PONG_PADDLE_X2) &&
             (next_y >= game->paddle2_y - PONG_BALL_RADIUS) &&
             (next_y <= game->paddle2_y + PONG_PADDLE_HEIGHT + PONG_BALL_RADIUS))
    {
        next_x = PONG_PADDLE_X2 - PONG_BALL_RADIUS;
        paddle_bounce(game, game->paddle2_y, -1.0f);
    }

    game->ball_x = next_x;
    game->ball_y = next_y;

    if (game->ball_x < -PONG_BALL_RADIUS)
    {
        score_point(game, 2);
    }
    else if (game->ball_x > (PONG_WIDTH + PONG_BALL_RADIUS))
    {
        score_point(game, 1);
    }
    game->sequence++;
}

void pong_game_make_render_state(const PongGameState * game, PongRenderState * render)
{
    render->ball_x = (int16_t) game->ball_x;
    render->ball_y = (int16_t) game->ball_y;
    render->paddle1_y = (int16_t) game->paddle1_y;
    render->paddle2_y = (int16_t) game->paddle2_y;
    render->score1 = game->score1;
    render->score2 = game->score2;
    render->winner = game->winner;
    render->mode = game->mode;
    render->sequence = game->sequence;
}
