#include <xmc_common.h>

#include "app_scheduler.h"
#include "hld_gpio.h"
#include "hld_wdt.h"

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 50, 0, Hld_GPIO_ToggleLED_0 )
TASK_LIST__END
/* clang-format on */

int main( void )
{
    for( uint32_t i = 0; i < 10; i++ )
    {
        for( uint32_t cnt = 0; cnt<65530; cnt++ )
        {
            Hld_GPIO_ToggleLED_0();
        }
    }

    Hld_GPIO_Init();

    Hld_WDT_Init();
    App_Scheduler_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        App_Scheduler_Run_Tasks( tasks );
    }
}