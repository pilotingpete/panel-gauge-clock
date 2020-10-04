#ifndef FEAT_RTC_H
#define FEAT_RTC_H

#include <xmc_common.h>

void FeatRTC_Init( void );
void FeatRTC_Proc( void );
void FeatRTC_SetTime( uint8_t hh, uint8_t mm, uint8_t ss );

#endif