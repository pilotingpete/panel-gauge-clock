#ifndef FEAT_GAUGE_DISP_H
#define FEAT_GAUGE_DISP_H

#include <xmc_common.h>

typedef enum
{
    FEAT_GAUGE_DISP__CAL_OK,
    FEAT_GAUGE_DISP__CLEAR,
    FEAT_GAUGE_DISP__COUNT
} feat_gauge_disp_calibration_t;

void FeatGaugeDisplay_Init( void );

void FeatGaugeDisplay_Proc( uint16_t dt_ms );

feat_gauge_disp_calibration_t FeatGaugeDisplay_GetCalibrationStatus( void );
void FeatGaugeDisplay_SetCalibrationStatus( feat_gauge_disp_calibration_t status );

#endif