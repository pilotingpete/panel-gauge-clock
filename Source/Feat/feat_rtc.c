#include "feat_rtc.h"

#include "feat_logger.h"
#include "xmc_rtc.h"

/* clang-format off */
XMC_RTC_CONFIG_t rtc_cfg =
{
  .time.hours = 0u,
  .time.minutes = 0u,
  .time.seconds = 0u,
  /* 
  32768kHz is 0x7FFFu, but the RTC is off by -7 min in 3 days.
  32715kHz is 0x7FCB, and should compensate for the error.
  the rtc is off by -20 min in 120 hrs
  32624kHz is 0x7F70, and should compensate for the error.
  */
  .prescaler = 0x7F70,
};
/* clang-format on */

static bool rtc_was_running = false;

void FeatRTC_Init( void )
{
    /* Battery-backed RTC domain may already be running with a valid time from before this boot
       (e.g. a brief power blip that reset the MCU core but not the RTC); capture that before
       XMC_RTC_Init()/Start() so callers can avoid clobbering a retained time. */
    rtc_was_running = XMC_RTC_IsRunning();

    XMC_RTC_Init( &rtc_cfg );

    XMC_RTC_Start();
}

bool FeatRTC_WasRunning( void )
{
    return rtc_was_running;
}

void FeatRTC_Proc( uint16_t dt_ms )
{
    XMC_RTC_TIME_t now;
    XMC_RTC_GetTime( &now );

    static uint32_t old_sec = 0;
    static bool first_run = true;

    /* now.seconds and old_sec are both in [0, 59]; a plain unsigned subtraction underflows to a
       huge value (always >= 5) whenever seconds wraps past 0, making this fire on every tick
       instead of every 5s. Compute the wraparound-safe elapsed time modulo 60 instead. */
    const uint32_t elapsed_sec = first_run ? 5u : ( now.seconds + 60u - old_sec ) % 60u;

    if( elapsed_sec >= 5 )
    {
        LOG( FEAT_LOGGER_LEVEL__INFO, "The time is %02d:%02d:%02d.", now.hours, now.minutes, now.seconds );
        old_sec = now.seconds;
        first_run = false;
    }
}

void FeatRTC_GetTime( feat_rtc_disp_time_t* const time )
{
    XMC_RTC_TIME_t now;
    XMC_RTC_GetTime( &now );

    const uint8_t hrs_24 = (uint8_t)now.hours;
    const uint8_t hrs_12 = hrs_24 % 12;
    time->hours = hrs_12 == 0 ? 12 : hrs_12;
    time->minutes = (uint8_t)now.minutes;
    time->seconds = (uint8_t)now.seconds;
}

void FeatRTC_SetTime( uint8_t hh, uint8_t mm )
{
    XMC_RTC_TIME_t time;
    time.hours = hh;
    time.minutes = mm;

    XMC_RTC_SetTime( &time );
}

void FeatRtc_AdjustTime( int16_t adjust_minutes )
{
#define MINUTES_IN_DAY ( 1440 )

    /* Get the current RTC time. */
    XMC_RTC_TIME_t now;
    XMC_RTC_GetTime( &now );

    /* The total minutes elapsed today. */
    uint16_t day_minutes = ( now.hours * 60 ) + now.minutes;

    /* Adjust the minutes +/- */
    day_minutes += adjust_minutes;

    /* Wrap around minutes if needed. */
    if( day_minutes >= MINUTES_IN_DAY )
    {
        day_minutes = 0u;
    }
    else if( day_minutes < 1 )
    {
        day_minutes = MINUTES_IN_DAY - 10;
    }

    /* Convert the adjusted minutes of the day back to hours and minutes. */
    XMC_RTC_TIME_t time;
    time.hours = day_minutes / 60u;
    time.minutes = day_minutes % 60u;

    /* Update the RTC time. */
    XMC_RTC_SetTime( &time );
}