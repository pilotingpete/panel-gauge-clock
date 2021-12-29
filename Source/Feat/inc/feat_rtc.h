#ifndef FEAT_RTC_H
#define FEAT_RTC_H

#include <xmc_common.h>

void FeatRTC_Init( void );
void FeatRTC_Proc( uint16_t dt_ms );
void FeatRTC_SetTime( uint8_t hh, uint8_t mm, uint8_t ss );

#endif