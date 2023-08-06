#include <xmc_common.h>

#include "app_scheduler.h"
#include "app_mode.h"
#include "feat_gauge_display.h"
#include "feat_pushbutton.h"
#include "feat_logger.h"
#include "feat_led.h"
#include "feat_nvm.h"
#include "feat_rtc.h"
#include "feat_uart.h"
#include "feat_wdt.h"

/* clang-format off */
TASK_LIST__BEGIN
    TASK_LIST__TASK( 5, 0, FeatPushbutton_Proc )
    TASK_LIST__TASK( 20, 0, AppMode_Proc )
    TASK_LIST__TASK( 1500, 0, FeatLED_BlipLED0 )
    TASK_LIST__TASK( 1000, 0, FeatWDT_Service )
    TASK_LIST__TASK( 100, 0, FeatGaugeDisplay_Proc )
    TASK_LIST__TASK( 1000, 0, FeatRTC_Proc )
TASK_LIST__END
/* clang-format on */

static void delay( uint32_t cycles )
{
    while( cycles > 0U )
    {
        __NOP();
        cycles--;
    }
}

int main( void )
{
    FeatUART_Init();
    FeatLED_Init();

    for( uint32_t i = 0; i < 10; i++ )
    {
        FeatLED_ToggleLED0(0u);
        delay(1000000);
        LOG( FEAT_LOGGER_LEVEL__DEBUG, "Initialization delay for %li.", 10 - i );
    }

    FeatNvm_Init();
    FeatRTC_Init();
    FeatPushbutton_Init();
    FeatGaugeDisplay_Init();
    FeatWDT_Init();
    
    AppScheduler_Init();
    AppMode_Init();

    while( 1U )
    {
        /* Run all the tasks in tasks[] */
        AppScheduler_RunTasks( tasks );
    }
}