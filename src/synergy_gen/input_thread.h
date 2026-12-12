/* generated thread header file - do not edit */
#ifndef INPUT_THREAD_H_
#define INPUT_THREAD_H_
#include "bsp_api.h"
#include "tx_api.h"
#include "hal_data.h"
#ifdef __cplusplus
                extern "C" void input_thread_entry(void);
                #else
extern void input_thread_entry(void);
#endif
#include "r_icu.h"
#include "r_external_irq_api.h"
#ifdef __cplusplus
extern "C" {
#endif
/* External IRQ on ICU Instance. */
extern const external_irq_instance_t g_button_down_irq;
#ifndef button_down_callback
void button_down_callback(external_irq_callback_args_t *p_args);
#endif
/* External IRQ on ICU Instance. */
extern const external_irq_instance_t g_button_up_irq;
#ifndef button_up_callback
void button_up_callback(external_irq_callback_args_t *p_args);
#endif
#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* INPUT_THREAD_H_ */
