#include <xmc_common.h>

#include "app_scheduler.h"
#include "feat_gpio.h"
#include "feat_wdt.h"

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 150, 0, Feat_GPIO_ToggleLED_0 )
    TASK_LIST__TASK( 1000, 0, Feat_WDT_Service )
TASK_LIST__END
/* clang-format on */

int main( void )
{
    Feat_GPIO_Init();

    #if 1
    //delay on boot
    for( uint32_t i = 0; i < 10; i++ )
    {
        for( uint32_t cnt = 0; cnt < 65530; cnt++ )
        {
            if(cnt % 100000 == 0 )
            {
                Feat_GPIO_ToggleLED_0();
            }
            
        }
    }
    #endif

    Feat_WDT_Init();
    App_Scheduler_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        App_Scheduler_Run_Tasks( tasks );
    }
}