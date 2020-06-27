#include <xmc_common.h>

#include "app_scheduler.h"
#include "feat_led.h"
#include "feat_rtc.h"
#include "feat_wdt.h"
#include "feat_uart.h"
#include "feat_gauge_display.h"

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 150, 0, FeatLED_ToggleLED0 )
    TASK_LIST__TASK( 1000, 0, FeatWDT_Service )
    TASK_LIST__TASK( 100, 0, FeatGaugeDisplay_Proc )
    TASK_LIST__TASK( 1000, 0, FeatRTC_Proc )
TASK_LIST__END
/* clang-format on */

int main( void )
{
    FeatLED_Init();
    FeatRTC_Init();
    FeatGaugeDisplay_Init();

    #if 1
    //delay on boot
    for( uint32_t i = 0; i < 10; i++ )
    {
        for( uint32_t cnt = 0; cnt < 65530; cnt++ )
        {
            if(cnt % 100000 == 0 )
            {
                FeatLED_ToggleLED0();
            }
            
        }
    }
    #endif

    FeatUART_Init();
    FeatWDT_Init();
    AppScheduler_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        AppScheduler_RunTasks( tasks );
    }
}