/* generated thread source file - do not edit */
#include "game_thread.h"

TX_THREAD game_thread;
void game_thread_create(void);
static void game_thread_func(ULONG thread_input);
static uint8_t game_thread_stack[4096] BSP_PLACE_IN_SECTION_V2(".stack.game_thread") BSP_ALIGN_VARIABLE_V2(BSP_STACK_ALIGNMENT);
void tx_startup_err_callback(void *p_instance, void *p_data);
void tx_startup_common_init(void);
extern bool g_ssp_common_initialized;
extern uint32_t g_ssp_common_thread_count;
extern TX_SEMAPHORE g_ssp_common_initialized_semaphore;

void game_thread_create(void)
{
    /* Increment count so we will know the number of ISDE created threads. */
    g_ssp_common_thread_count++;

    /* Initialize each kernel object. */

    UINT err;
    err = tx_thread_create (&game_thread, (CHAR*) "Game Thread", game_thread_func, (ULONG) NULL, &game_thread_stack,
                            4096, 5, 5, 0, TX_AUTO_START);
    if (TX_SUCCESS != err)
    {
        tx_startup_err_callback (&game_thread, 0);
    }
}

static void game_thread_func(ULONG thread_input)
{
    /* Not currently using thread_input. */
    SSP_PARAMETER_NOT_USED (thread_input);

    /* Initialize common components */
    tx_startup_common_init ();

    /* Initialize each module instance. */

    /* Enter user code for this thread. */
    game_thread_entry ();
}
