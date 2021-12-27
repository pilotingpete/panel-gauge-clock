#include "feat_rtc.h"
#include "feat_logger.h"

//#include "feat_uart.h"
#include "xmc_rtc.h"

/* clang-format off */
XMC_RTC_CONFIG_t rtc_cfg =
{
  .time.hours = 0u,
  .time.minutes = 0u,
  .time.seconds = 0u,
  .prescaler = 0x7FFFu
};
/* clang-format on */

void FeatRTC_Init( void )
{
    XMC_RTC_Init( &rtc_cfg );

    XMC_RTC_Start();
}

void FeatRTC_Proc( void )
{
    XMC_RTC_TIME_t now;
    XMC_RTC_GetTime( &now );

    static uint32_t old_sec = 99;

    if( old_sec != now.seconds )
    {
        //FeatUART_PrintTime( now.hours, now.minutes, now.seconds );
        //LOG( FEAT_LOGGER_LEVEL__INFO, "The time is %02d:%02d:%02d.", now.hours, now.minutes, now.seconds );

        old_sec = now.seconds;
    }
}
