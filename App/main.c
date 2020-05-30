#include <xmc_common.h>

#include "hld_gpio.h"
#include "app_scheduler.h"

#define TICKS_PER_SECOND 1000

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 1000, 0, Hld_GPIO_ToggleLED_0 )
TASK_LIST__END
/* clang-format on */

int main( void )
{
    /* Initialize SysTick and interrupt. */
    SysTick_Config( SystemCoreClock / TICKS_PER_SECOND );

    Hld_GPIO_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        App_Scheduler_Run_Tasks( tasks );
    }
}

/* ISR called at regular intervals and advances the scheduler tick counter. */
void SysTick_Handler( void )
{
    App_Scheduler_Bump_Sys_Tick();
}
