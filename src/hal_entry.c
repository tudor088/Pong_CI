/* HAL-only entry function */
#include "hal_data.h"
#include "pong_app.h"

void tx_application_define_user(void * first_unused_memory);

void tx_application_define_user(void * first_unused_memory)
{
    SSP_PARAMETER_NOT_USED(first_unused_memory);
    pong_app_init();
}

void hal_entry(void)
{
    /* No application objects are created here. */
}
