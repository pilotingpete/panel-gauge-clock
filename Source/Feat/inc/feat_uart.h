#ifndef FEAT_UART_H
#define FEAT_UART_H

#include <stdio.h>
#include <xmc_common.h>

void FeatUART_Init( void );

void FeatUART_PrintLine( char *msg );

void FeatUART_PrintTime( uint8_t hh, uint8_t mm, uint8_t ss );

void FeatUART_PrintMessage( char* msg );

void FeatUART_HelloWorld( void );

#endif