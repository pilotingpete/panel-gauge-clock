#ifndef FEAT_RTC_H
#define FEAT_RTC_H

#include <xmc_common.h>

typedef struct
{
    uint8_t hours;
    uint8_t minutes;
    uint8_t seconds;
} feat_rtc_disp_time_t;

void FeatRTC_Init( void );
bool FeatRTC_WasRunning( void );
void FeatRTC_Proc( uint16_t dt_ms );
void FeatRTC_SetTime( uint8_t hh, uint8_t mm );
void FeatRtc_AdjustTime( int16_t adjust_minutes );
void FeatRTC_GetTime( feat_rtc_disp_time_t * const time );

#endif