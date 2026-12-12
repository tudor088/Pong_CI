#ifndef INPUT_TEST_H_
#define INPUT_TEST_H_

#include <stdint.h>
#include "gx_api.h"

#define INPUT_TEST_P1_UP       (1u << 0)
#define INPUT_TEST_P1_DOWN     (1u << 1)
#define INPUT_TEST_P2_UP       (1u << 2)
#define INPUT_TEST_P2_DOWN     (1u << 3)
#define INPUT_TEST_DISPLAY_FLAG (1u << 0)

extern volatile uint8_t g_input_test_buttons;
extern volatile uint32_t g_input_test_irq_up_count;
extern volatile uint32_t g_input_test_irq_down_count;
extern volatile uint32_t g_input_test_touch_scan_count;
extern volatile uint32_t g_input_test_touch_error_count;

void input_test_window_draw(GX_WIDGET * widget);
void pong_window_draw(GX_WIDGET * widget);

#endif /* INPUT_TEST_H_ */
