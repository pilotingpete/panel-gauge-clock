#ifndef FEAT_LED_H
#define FEAT_LED_H

#include <xmc_gpio.h>

void FeatLED_Init( void );

void FeatLED_ToggleLED0( uint16_t dt_ms );
void FeatLED_BlipLED0( uint16_t dt_ms );

#endif