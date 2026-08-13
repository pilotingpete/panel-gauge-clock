#include "app_mode.h"

#include "feat_logger.h"
#include "feat_pushbutton.h"
#include "feat_gauge_display.h"

static app_mode_t app_mode = APP_MODE__INIT;
static app_mode_t last_app_mode = APP_MODE__COUNT;

void AppMode_Init( void )
{
    app_mode = APP_MODE__INIT;
}

void AppMode_Proc( uint16_t dt_ms )
{
    if( app_mode != last_app_mode )
    {
        LOG( FEAT_LOGGER_LEVEL__INFO, "Application mode transition from %d to %d.", last_app_mode, app_mode );
        last_app_mode = app_mode;
    }

    switch( app_mode )
    {
        case APP_MODE__INIT:
            app_mode = APP_MODE__RUN;
            break;

        case APP_MODE__RUN:

            if( FeatPushbutton_GetStatus( FEAT_PB_NAME__ENTER ) == FEAT_PB_STATUS__HELD )
            {
                app_mode = APP_MODE__CALIBRATE;
                FeatGaugeDisplay_SetCalibrationStatus( FEAT_GAUGE_DISP__CLEAR );
            }

            break;

        case APP_MODE__CALIBRATE:

            if( ( FeatGaugeDisplay_GetCalibrationStatus() == FEAT_GAUGE_DISP__CAL_OK ) )
            {
                app_mode = APP_MODE__RUN;
            }
            break;

        default:
            break;
    }
}

app_mode_t AppMode_GetMode( void )
{
    return app_mode;
}
