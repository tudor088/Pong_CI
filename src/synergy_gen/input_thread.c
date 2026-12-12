/* generated thread source file - do not edit */
#include "input_thread.h"

TX_THREAD input_thread;
void input_thread_create(void);
static void input_thread_func(ULONG thread_input);
static uint8_t input_thread_stack[4096] BSP_PLACE_IN_SECTION_V2(".stack.input_thread") BSP_ALIGN_VARIABLE_V2(BSP_STACK_ALIGNMENT);
void tx_startup_err_callback(void *p_instance, void *p_data);
void tx_startup_common_init(void);
#if (12) != BSP_IRQ_DISABLED
#if !defined(SSP_SUPPRESS_ISR_g_button_down_irq) && !defined(SSP_SUPPRESS_ISR_ICU10)
SSP_VECTOR_DEFINE( icu_irq_isr, ICU, IRQ10);
#endif
#endif
static icu_instance_ctrl_t g_button_down_irq_ctrl;
static const external_irq_cfg_t g_button_down_irq_cfg =
{ .channel = 10, .trigger = EXTERNAL_IRQ_TRIG_BOTH_EDGE, .filter_enable = true, .pclk_div = EXTERNAL_IRQ_PCLK_DIV_BY_64,
  .autostart = true, .p_callback = button_down_callback, .p_context = &g_button_down_irq, .p_extend = NULL, .irq_ipl =
          (12), };
/* Instance structure to use this module. */
const external_irq_instance_t g_button_down_irq =
{ .p_ctrl = &g_button_down_irq_ctrl, .p_cfg = &g_button_down_irq_cfg, .p_api = &g_external_irq_on_icu };
#if (12) != BSP_IRQ_DISABLED
#if !defined(SSP_SUPPRESS_ISR_g_button_up_irq) && !defined(SSP_SUPPRESS_ISR_ICU11)
SSP_VECTOR_DEFINE( icu_irq_isr, ICU, IRQ11);
#endif
#endif
static icu_instance_ctrl_t g_button_up_irq_ctrl;
static const external_irq_cfg_t g_button_up_irq_cfg =
        { .channel = 11, .trigger = EXTERNAL_IRQ_TRIG_BOTH_EDGE, .filter_enable = true, .pclk_div =
                  EXTERNAL_IRQ_PCLK_DIV_BY_64,
          .autostart = true, .p_callback = button_up_callback, .p_context = &g_button_up_irq, .p_extend = NULL,
          .irq_ipl = (12), };
/* Instance structure to use this module. */
const external_irq_instance_t g_button_up_irq =
{ .p_ctrl = &g_button_up_irq_ctrl, .p_cfg = &g_button_up_irq_cfg, .p_api = &g_external_irq_on_icu };
extern bool g_ssp_common_initialized;
extern uint32_t g_ssp_common_thread_count;
extern TX_SEMAPHORE g_ssp_common_initialized_semaphore;

void input_thread_create(void)
{
    /* Increment count so we will know the number of ISDE created threads. */
    g_ssp_common_thread_count++;

    /* Initialize each kernel object. */

    UINT err;
    err = tx_thread_create (&input_thread, (CHAR*) "Input Thread", input_thread_func, (ULONG) NULL, &input_thread_stack,
                            4096, 4, 4, 0, TX_AUTO_START);
    if (TX_SUCCESS != err)
    {
        tx_startup_err_callback (&input_thread, 0);
    }
}

static void input_thread_func(ULONG thread_input)
{
    /* Not currently using thread_input. */
    SSP_PARAMETER_NOT_USED (thread_input);

    /* Initialize common components */
    tx_startup_common_init ();

    /* Initialize each module instance. */

    /* Enter user code for this thread. */
    input_thread_entry ();
}
