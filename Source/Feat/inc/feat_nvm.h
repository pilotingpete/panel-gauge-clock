#ifndef FEAT_NVM_H
#define FEAT_NVM_H

#include <xmc1_flash.h>
#include <xmc_common.h>

void FeatNvm_Commit( void );

void FeatNvm_Init( void );

uint16_t FeatNvm_GetMaxCountHours();
void FeatNvm_SetMaxCountHours( uint16_t counts );
uint16_t FeatNvm_GetMinCountHours();
void FeatNvm_SetMinCountHours( uint16_t counts );
uint16_t FeatNvm_GetMaxCountMinutes();
void FeatNvm_SetMaxCountMinutes( uint16_t counts );
uint16_t FeatNvm_GetMinCountMinutes();
void FeatNvm_SetMinCountMinutes( uint16_t counts );

#endif