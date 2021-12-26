#include <xmc_common.h>

#include "app_scheduler.h"
#include "feat_gauge_display.h"
#include "feat_led.h"
#include "feat_nvm.h"
#include "feat_rtc.h"
#include "feat_uart.h"
#include "feat_wdt.h"

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 2000, 0, FeatLED_ToggleLED0 )
    TASK_LIST__TASK( 1000, 0, FeatWDT_Service )
    TASK_LIST__TASK( 100, 0, FeatGaugeDisplay_Proc )
    TASK_LIST__TASK( 1000, 0, FeatRTC_Proc )
TASK_LIST__END
/* clang-format on */

int main( void )
{
    FeatUART_Init();
    FeatNvm_Init();
    FeatLED_Init();
    FeatRTC_Init();
    FeatGaugeDisplay_Init();
    FeatWDT_Init();

    AppScheduler_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        AppScheduler_RunTasks( tasks );
    }
}