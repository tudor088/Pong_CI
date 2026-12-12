

#include "gui/guiapp_resources.h"
#include "gui/guiapp_specifications.h"

#include "main_thread.h"
#include "input_test.h"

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

    draw_input_indicator(92, "P1 UP    S1", INPUT_TEST_P1_UP);
    draw_input_indicator(126, "P1 DOWN  S3", INPUT_TEST_P1_DOWN);
    draw_input_indicator(160, "P2 UP    S4", INPUT_TEST_P2_UP);
    draw_input_indicator(194, "P2 DOWN  S5", INPUT_TEST_P2_DOWN);
}

UINT window1_handler(GX_WINDOW *widget, GX_EVENT *event_ptr)
{
    UINT result = gx_window_event_process(widget, event_ptr);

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
