#ifndef APP_MODE_H
#define APP_MODE_H

/** @file
 * Application operation mode.
 */

#include <xmc_common.h>

typedef enum
{
    APP_MODE__INIT,
    APP_MODE__RUN,
    APP_MODE__CALIBRATE,
    APP_MODE__COUNT
} app_mode_t;

void AppMode_Init( void );
void AppMode_Proc( uint16_t dt_ms );
app_mode_t AppMode_GetMode( void );
void AppMode_SetCalibrationOk( bool status );

#endif