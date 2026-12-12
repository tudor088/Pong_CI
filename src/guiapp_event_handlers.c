

#include "gui/guiapp_resources.h"
#include "gui/guiapp_specifications.h"

#include "main_thread.h"
#include "input_test.h"
#include "pong_app.h"

#include <stdio.h>

static bool button_enabled = false;

extern GX_WINDOW_ROOT * p_window_root;

static UINT show_window(GX_WINDOW * p_new, GX_WIDGET * p_widget, bool detach_old);
static void update_prompt_text_id(GX_WIDGET * p_widget, GX_RESOURCE_ID id, UINT string_id);
static void update_button_text_id(GX_WIDGET * p_widget, GX_RESOURCE_ID id, UINT string_id);

static void draw_input_indicator(GX_VALUE y, GX_CONST GX_CHAR * label, uint8_t mask)
{
    GX_RECTANGLE rectangle = { 12, y, 28, (GX_VALUE) (y + 16) };
    GX_RESOURCE_ID fill = (0 != (g_input_test_buttons & mask)) ?
                          GX_COLOR_ID_WINDOW_FILL : GX_COLOR_ID_SHADOW;

    gx_context_brush_define(GX_COLOR_ID_TEXT, fill, GX_BRUSH_SOLID_FILL);
    gx_canvas_rectangle_draw(&rectangle);
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_CANVAS, GX_BRUSH_SOLID_FILL);
    gx_canvas_text_draw(38, (GX_VALUE) (y + 2), label, -1);
}

void input_test_window_draw(GX_WIDGET * widget)
{
    gx_window_draw((GX_WINDOW *) widget);
    gx_context_font_set(GX_FONT_ID_PROMPT);
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_CANVAS, GX_BRUSH_SOLID_FILL);
    gx_canvas_text_draw(18, 38, "FOUR-BUTTON INPUT TEST", -1);

    draw_input_indicator(92, "P1 UP    S3", INPUT_TEST_P1_DOWN);
    draw_input_indicator(126, "P1 DOWN  S1", INPUT_TEST_P1_UP);
    draw_input_indicator(160, "P2 UP    S4", INPUT_TEST_P2_UP);
    draw_input_indicator(194, "P2 DOWN  S5", INPUT_TEST_P2_DOWN);
}

static void draw_text(GX_VALUE x, GX_VALUE y, GX_CONST GX_CHAR * text)
{
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_CANVAS, GX_BRUSH_SOLID_FILL);
    gx_canvas_text_draw(x, y, text, -1);
}

static void draw_centered_text(GX_VALUE y, GX_CONST GX_CHAR * text)
{
    GX_FONT * font = GX_NULL;
    GX_VALUE width = 0;
    GX_VALUE x;

    (void) gx_context_font_get(GX_FONT_ID_PROMPT, &font);
    if ((GX_NULL != font) && (GX_SUCCESS == gx_system_string_width_get(font, text, -1, &width)))
    {
        x = (width < 240) ? (GX_VALUE) ((240 - width) / 2) : 2;
    }
    else
    {
        x = 2;
    }
    draw_text(x, y, text);
}

static void draw_game_screen(const PongRenderState * render)
{
    GX_RECTANGLE rectangle;
    char score_text[24];

    gx_context_font_set(GX_FONT_ID_PROMPT);
    (void) snprintf(score_text, sizeof(score_text), "PONG       %u : %u",
                    (unsigned int) render->score1, (unsigned int) render->score2);
    draw_text(45, 18, score_text);

    rectangle.gx_rectangle_left = 0;
    rectangle.gx_rectangle_top = 48;
    rectangle.gx_rectangle_right = 239;
    rectangle.gx_rectangle_bottom = 49;
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_SHADOW, GX_BRUSH_SOLID_FILL);
    gx_canvas_rectangle_draw(&rectangle);

    rectangle.gx_rectangle_left = 0;
    rectangle.gx_rectangle_top = 310;
    rectangle.gx_rectangle_right = 239;
    rectangle.gx_rectangle_bottom = 311;
    gx_canvas_rectangle_draw(&rectangle);

    rectangle.gx_rectangle_left = 10;
    rectangle.gx_rectangle_top = (GX_VALUE) render->paddle1_y;
    rectangle.gx_rectangle_right = 16;
    rectangle.gx_rectangle_bottom = (GX_VALUE) (render->paddle1_y + 40);
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_TEXT, GX_BRUSH_SOLID_FILL);
    gx_canvas_rectangle_draw(&rectangle);

    rectangle.gx_rectangle_left = 224;
    rectangle.gx_rectangle_top = (GX_VALUE) render->paddle2_y;
    rectangle.gx_rectangle_right = 230;
    rectangle.gx_rectangle_bottom = (GX_VALUE) (render->paddle2_y + 40);
    gx_canvas_rectangle_draw(&rectangle);

    rectangle.gx_rectangle_left = (GX_VALUE) (render->ball_x - 3);
    rectangle.gx_rectangle_top = (GX_VALUE) (render->ball_y - 3);
    rectangle.gx_rectangle_right = (GX_VALUE) (render->ball_x + 3);
    rectangle.gx_rectangle_bottom = (GX_VALUE) (render->ball_y + 3);
    gx_context_brush_define(GX_COLOR_ID_TEXT, GX_COLOR_ID_SHADOW, GX_BRUSH_SOLID_FILL);
    gx_canvas_rectangle_draw(&rectangle);

    if (PONG_MODE_MENU == render->mode)
    {
        draw_centered_text(90, "LOCAL TWO-PLAYER");
        draw_centered_text(118, "TOUCH TO START");
        draw_centered_text(250, "P1: S3 UP / S1 DOWN");
    }
    else if (PONG_MODE_SERVE == render->mode)
    {
        draw_centered_text(82, "READY");
        draw_centered_text(285, "TOUCH TOP TO PAUSE");
    }
    else if (PONG_MODE_PAUSED == render->mode)
    {
        draw_centered_text(100, "PAUSED");
        draw_centered_text(130, "TOUCH TO RESUME");
        draw_centered_text(160, "TOUCH AGAIN TO RESTART");
    }
    else if (PONG_MODE_GAME_OVER == render->mode)
    {
        draw_centered_text(100, "GAME OVER");
        (void) snprintf(score_text, sizeof(score_text), "PLAYER %u WINS",
                        (unsigned int) render->winner);
        draw_centered_text(130, score_text);
        draw_centered_text(170, "TOUCH TO RESTART");
    }
    else
    {
        draw_centered_text(285, "TOUCH TOP TO PAUSE");
    }
}

void pong_window_draw(GX_WIDGET * widget)
{
    PongRenderState render;

    g_pong_performance.guix_draw_count++;
    gx_window_draw((GX_WINDOW *) widget);
    if (g_pong_diagnostic_mode)
    {
        input_test_window_draw(widget);
        return;
    }

    pong_copy_render(&render);
    draw_game_screen(&render);
}

static void handle_game_touch(GX_EVENT * event_ptr)
{
    GX_POINT point = event_ptr->gx_event_payload.gx_event_pointdata;
    PongRenderState render;

    if (GX_EVENT_PEN_UP != event_ptr->gx_event_type)
    {
        return;
    }

    pong_copy_render(&render);
    if (PONG_MODE_MENU == render.mode)
    {
        (void) pong_send_command(PONG_COMMAND_START);
    }
    else if (PONG_MODE_PLAYING == render.mode || PONG_MODE_SERVE == render.mode)
    {
        if (point.gx_point_y <= 48)
        {
            (void) pong_send_command(PONG_COMMAND_PAUSE);
        }
    }
    else if (PONG_MODE_PAUSED == render.mode)
    {
        if (point.gx_point_y < 150)
        {
            (void) pong_send_command(PONG_COMMAND_RESUME);
        }
        else
        {
            (void) pong_send_command(PONG_COMMAND_RESTART);
        }
    }
    else if (PONG_MODE_GAME_OVER == render.mode)
    {
        (void) pong_send_command(PONG_COMMAND_RESTART);
    }
}

UINT window1_handler(GX_WINDOW *widget, GX_EVENT *event_ptr)
{
    UINT result = gx_window_event_process(widget, event_ptr);

    handle_game_touch(event_ptr);

    switch (event_ptr->gx_event_type)
    {
    case GX_SIGNAL(ID_BUTTONENABLER, GX_EVENT_TOGGLE_ON):
        button_enabled = true;
        update_button_text_id(widget->gx_widget_parent, ID_WINDOWCHANGER, GX_STRING_ID_BUTTON_ENABLED);
        update_prompt_text_id(widget->gx_widget_parent, ID_INSTRUCTIONS, GX_STRING_ID_INSTRUCT_BUTTON);
        break;
    case GX_SIGNAL(ID_BUTTONENABLER, GX_EVENT_TOGGLE_OFF):
        button_enabled = false;
        update_button_text_id(widget->gx_widget_parent, ID_WINDOWCHANGER, GX_STRING_ID_BUTTON_DISABLED);
        update_prompt_text_id(widget->gx_widget_parent, ID_INSTRUCTIONS, GX_STRING_ID_INSTRUCT_CHECKBOX);
        break;
    case GX_SIGNAL(ID_WINDOWCHANGER, GX_EVENT_CLICKED):
        if(button_enabled){
            show_window((GX_WINDOW*)&window2, (GX_WIDGET*)widget, true);
        }
        break;
    default:
        gx_window_event_process(widget, event_ptr);
        break;
    }

    return result;
}

UINT window2_handler(GX_WINDOW *widget, GX_EVENT *event_ptr)
{
    UINT result = gx_window_event_process(widget, event_ptr);

    switch (event_ptr->gx_event_type){
        case GX_EVENT_PEN_UP:
            show_window((GX_WINDOW*)&window1, (GX_WIDGET*)widget, true);
            break;
        default:
            result = gx_window_event_process(widget, event_ptr);
            break;
    }
    return result;
}

static UINT show_window(GX_WINDOW * p_new, GX_WIDGET * p_widget, bool detach_old)
{
    UINT err = GX_SUCCESS;

    if (!p_new->gx_widget_parent)
    {
        err = gx_widget_attach(p_window_root, p_new);
    }
    else
    {
        err = gx_widget_show(p_new);
    }

    gx_system_focus_claim(p_new);

    GX_WIDGET * p_old = p_widget;
    if (p_old && detach_old)
    {
        if (p_old != (GX_WIDGET*)p_new)
        {
            gx_widget_detach(p_old);
        }
    }

    return err;
}

static void update_prompt_text_id(GX_WIDGET * p_widget, GX_RESOURCE_ID id, UINT string_id)
{
    GX_PROMPT * p_prompt = NULL;

    ssp_err_t err = (ssp_err_t)gx_widget_find(p_widget, (USHORT)id, GX_SEARCH_DEPTH_INFINITE, (GX_WIDGET**)&p_prompt);
    if (TX_SUCCESS == err)
    {
        gx_prompt_text_id_set(p_prompt, string_id);
    }
}

static void update_button_text_id(GX_WIDGET * p_widget, GX_RESOURCE_ID id, UINT string_id)
{
    GX_TEXT_BUTTON * p_button = NULL;

    ssp_err_t err = (ssp_err_t)gx_widget_find(p_widget, (USHORT)id, GX_SEARCH_DEPTH_INFINITE, (GX_WIDGET**)&p_button);
    if (TX_SUCCESS == err)
    {
        gx_text_button_text_id_set(p_button, string_id);
    }
}
