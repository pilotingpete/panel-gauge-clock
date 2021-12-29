#ifndef FEAT_WDT_H
#define FEAT_WDT_H

#include "xmc_common.h"

void FeatWDT_Init( void );

void FeatWDT_Service( uint16_t dt_ms );

#endif