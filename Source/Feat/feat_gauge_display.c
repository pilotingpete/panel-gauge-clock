#include "feat_gauge_display.h"

#include <stdlib.h>
#include <xmc_bccu.h>
#include <xmc_gpio.h>
#include <xmc_scu.h>

#include "app_mode.h"
#include "feat_led.h"
#include "feat_logger.h"
#include "feat_nvm.h"
#include "feat_pushbutton.h"
#include "feat_rtc.h"
#include "feat_wdt.h"

#define CHEN_MSK ( 0x10 | 0x20 ) /* Enable Mask for CH 4 and 5. */

#define HOURS_CH BCCU0_CH4
#define HOURS_PIN P0_8
#define MINUTES_CH BCCU0_CH5
#define MINUTES_PIN P0_9

typedef enum
{
    CAL_STATE__INIT,
    CAL_STATE__MAX_HOURS,
    CAL_STATE__MIN_HOURS,
    CAL_STATE__MAX_MINUTES,
    CAL_STATE__MIN_MINUTES,
    CAL_STATE__SAVE_CAL,
    CAL_STATE__DONE,
    CAL_STATE__COUNT
} cal_state_t;

/* App level driver information for hour and minute display. */
static uint16_t hh_max_counts = 0;
static uint16_t hh_min_counts = 0;
static uint16_t mm_max_counts = 0;
static uint16_t mm_min_counts = 0;

static feat_gauge_disp_calibration_t cal_status = FEAT_GAUGE_DISP__CAL_OK;
static cal_state_t cal_state = CAL_STATE__INIT;

/* clang-format off */

XMC_SCU_CLOCK_CONFIG_t clock_cfg =
{
    .pclk_src = XMC_SCU_CLOCK_PCLKSRC_DOUBLE_MCLK,
    .fdiv = 0,
    .idiv = 1
};

XMC_BCCU_GLOBAL_CONFIG_t bccu_global_cfg =
{
    .fclk_ps = 0x50,                       /**< 800 kHz @PCLK = 64 MHz */
    .dclk_ps = 0xdb,                       /**< 292.237 kHz @PCLK = 64 MHz */
    .bclk_sel = XMC_BCCU_BCLK_MODE_NORMAL  /**< 200 kHz @PCLK = 64 MHz */
};

XMC_BCCU_CH_CONFIG_t dac_bccu_cfg =
{
    .pack_en = 0,     /**< Disable packer. */
    .dim_bypass = 1,  /**< Bypass dimming input. */
    .gate_en = 0,     /**< Disable gating. */
    .flick_wd_en = 0  /**< Disable flicker watchdog. */
};

XMC_GPIO_CONFIG_t dac_output_cfg =
{
    /* Suitable for both Ch 4 and 5. */
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL_ALT1,
    .output_level = XMC_GPIO_OUTPUT_LEVEL_LOW
};

/* clang-format on */

void adjust_time( void );
void update_display( void );
void calibrate_display( void );
void set_display_counts( uint16_t hour_count, uint16_t minute_count );
void transition( cal_state_t* current_state, cal_state_t next_state );
void adjust_counts( uint16_t* val, int16_t adj_val, uint16_t min, uint16_t max );
uint16_t linear_interp( uint16_t raw_time, uint16_t min_time, uint16_t max_time, uint16_t min_counts, uint16_t max_counts );

void FeatGaugeDisplay_Init( void )
{
    /* Initialize display driver structures with NVM data. */
    hh_max_counts = FeatNvm_GetMaxCountHours();
    hh_min_counts = FeatNvm_GetMinCountHours();
    mm_max_counts = FeatNvm_GetMaxCountMinutes();
    mm_min_counts = FeatNvm_GetMinCountMinutes();

    LOG( FEAT_LOGGER_LEVEL__DEBUG, "hh_max_counts = %d, hh_min_counts = %d, mm_max_counts = %d, mm_min_counts = %d", hh_max_counts, hh_min_counts, mm_max_counts, mm_min_counts );

    /* Only seed a default time on a genuine cold start; don't stomp on a time already retained by
       the battery-backed RTC domain across a reboot. */
    if( !FeatRTC_WasRunning() )
    {
        FeatRTC_SetTime( 12, 30 );
    }

    /* Configure global BCCU. */
    XMC_BCCU_GlobalInit( BCCU0, &bccu_global_cfg );

    /* Configure BCCU channels. */
    XMC_BCCU_CH_Init( HOURS_CH, &dac_bccu_cfg );
    XMC_BCCU_CH_Init( MINUTES_CH, &dac_bccu_cfg );

    /* Enable both channels. */
    XMC_BCCU_ConcurrentEnableChannels( BCCU0, CHEN_MSK );

    /* Configure output pins. */
    XMC_GPIO_Init( HOURS_PIN, &dac_output_cfg );
    XMC_GPIO_Init( MINUTES_PIN, &dac_output_cfg );
}

void FeatGaugeDisplay_Proc( uint16_t dt_ms )
{
    switch( AppMode_GetMode() )
    {
        case APP_MODE__RUN:
            adjust_time();
            update_display();
            cal_state = CAL_STATE__INIT;
            break;

        case APP_MODE__CALIBRATE:
            calibrate_display();
            break;

        case APP_MODE__INIT:
        case APP_MODE__COUNT:
        default:
            break;
    }
}

feat_gauge_disp_calibration_t FeatGaugeDisplay_GetCalibrationStatus( void )
{
    return cal_status;
}

void FeatGaugeDisplay_SetCalibrationStatus( feat_gauge_disp_calibration_t status )
{
    cal_status = status;
}

uint16_t linear_interp( uint16_t raw_time, uint16_t min_time, uint16_t max_time, uint16_t min_counts, uint16_t max_counts )
{
    return ( ( ( raw_time - min_time ) * ( max_counts - min_counts ) ) / ( max_time - min_time ) + min_counts );
}

void adjust_time( void )
{
    int16_t adjust_minutes = 0;

    if( FeatPushbutton_GetStatus( FEAT_PB_NAME__INCR ) == FEAT_PB_STATUS__PRESSED )
    {
        adjust_minutes += 1;
    }
    else if( FeatPushbutton_GetStatus( FEAT_PB_NAME__INCR ) == FEAT_PB_STATUS__HELD )
    {
        adjust_minutes += 5;
    }
    else if( FeatPushbutton_GetStatus( FEAT_PB_NAME__DECR ) == FEAT_PB_STATUS__PRESSED )
    {
        adjust_minutes -= 1;
    }
    else if( FeatPushbutton_GetStatus( FEAT_PB_NAME__DECR ) == FEAT_PB_STATUS__HELD )
    {
        adjust_minutes -= 5;
    }

    if( adjust_minutes != 0 )
    {
        FeatRtc_AdjustTime( adjust_minutes );
    }
}

void update_display( void )
{
    feat_rtc_disp_time_t now;
    FeatRTC_GetTime( &now );

    const uint8_t hh_max_time = 12u;
    const uint8_t hh_min_time = 0u;
    const uint8_t mm_max_time = 59u;
    const uint8_t mm_min_time = 0u;

    /* Calculate Hours into display counts. */
    const uint16_t hour_count = linear_interp( now.hours, hh_min_time, hh_max_time, hh_min_counts, hh_max_counts );
    /* Calculate the fractional part of an hour to add to the hours display count. The hour sweep
       runs opposite the minute sweep (ramps from the per-hour span down to 0 across the hour,
       rather than 0 up to the span), so this can't just mirror the minute/second term below. Do the
       span subtraction in signed 32-bit math so it's correct regardless of whether hh_min_counts or
       hh_max_counts is numerically larger, instead of silently underflowing as a uint16_t. */
    const int32_t hh_span = ( (int32_t)hh_min_counts - (int32_t)hh_max_counts ) / 12;
    const int32_t min_of_hour_count = ( hh_span * ( 60 - (int32_t)now.minutes ) ) / 60;
    //LOG( FEAT_LOGGER_LEVEL__DEBUG, "now.hours = %d, hh_min_time = %d, hh_max_time = %d, hh_max_counts = %d, hh_min_counts = %d", now.hours, hh_min_time, hh_max_time, hh_max_counts, hh_min_counts );

    /* Calculate minutes into display counts.*/
    const uint16_t minute_count = linear_interp( now.minutes, mm_min_time, mm_max_time, mm_min_counts, mm_max_counts );
    /* Calculate the fractional part of a minute to add to the minutes display count. */
    const uint16_t sec_of_min_count = linear_interp( now.seconds, 0, 60, 0, ( ( mm_max_counts - mm_min_counts ) / 60 ) );
    //LOG( FEAT_LOGGER_LEVEL__DEBUG, "now.minutes = %d, mm_min_time = %d, mm_max_time = %d, mm_max_counts = %d, mm_min_counts = %d", now.minutes, mm_min_time, mm_max_time, mm_max_counts, mm_min_counts );


    /* Set new channel intensity values. */
    XMC_BCCU_CH_SetTargetIntensity( HOURS_CH, (uint32_t)( (int32_t)hour_count + min_of_hour_count ) );
    XMC_BCCU_CH_SetTargetIntensity( MINUTES_CH, minute_count + sec_of_min_count );

    /* Transition all BCCU channels to their new intensity values. */
    XMC_BCCU_ConcurrentStartLinearWalk( BCCU0, CHEN_MSK );

    //LOG( FEAT_LOGGER_LEVEL__DEBUG, "hour_count = %d, min_of_hour_count = %d", hour_count, min_of_hour_count );
}

void calibrate_display( void )
{
    int8_t adj_val = 0;
    if( FeatPushbutton_GetStatus( FEAT_PB_NAME__INCR ) >= FEAT_PB_STATUS__PRESSED )
    { /* If pressed or held. */
        adj_val = 5;
    }
    else if( FeatPushbutton_GetStatus( FEAT_PB_NAME__DECR ) >= FEAT_PB_STATUS__PRESSED )
    { /* If pressed or held. */
        adj_val = -5;
    }

    //LOG( FEAT_LOGGER_LEVEL__DEBUG, "hh_max_counts = %d, hh_min_counts = %d, mm_max_counts = %d, mm_min_counts = %d", hh_max_counts, hh_min_counts, mm_max_counts, mm_min_counts );

    switch( cal_state )
    {
        case CAL_STATE__INIT:
            set_display_counts( 0, 0 );
            cal_state = CAL_STATE__MAX_HOURS;
            LOG( FEAT_LOGGER_LEVEL__INFO, "Calibration state transition from %d to %d.", cal_state, CAL_STATE__MAX_HOURS );
            break;

        case CAL_STATE__MAX_HOURS:
            adjust_counts( &hh_max_counts, adj_val, 0, 4095 );
            set_display_counts( hh_max_counts, 0 );
            transition( &cal_state, CAL_STATE__MIN_HOURS );
            break;

        case CAL_STATE__MIN_HOURS:
            adjust_counts( &hh_min_counts, adj_val, 0, 4095 );
            set_display_counts( hh_min_counts, 0 );
            transition( &cal_state, CAL_STATE__MAX_MINUTES );
            break;

        case CAL_STATE__MAX_MINUTES:
            adjust_counts( &mm_max_counts, adj_val, 0, 4095 );
            set_display_counts( 0, mm_max_counts );
            transition( &cal_state, CAL_STATE__MIN_MINUTES );
            break;

        case CAL_STATE__MIN_MINUTES:
            adjust_counts( &mm_min_counts, adj_val, 0, 4095 );
            set_display_counts( 0, mm_min_counts );
            transition( &cal_state, CAL_STATE__SAVE_CAL );
            break;

        case CAL_STATE__SAVE_CAL:
            LOG( FEAT_LOGGER_LEVEL__INFO, "Calibration complete.");
            LOG( FEAT_LOGGER_LEVEL__INFO, "hh_max_counts = %d, hh_min_counts = %d, mm_max_counts = %d, mm_min_counts = %d", hh_max_counts, hh_min_counts, mm_max_counts, mm_min_counts );

            /* Commit to NVM */
            FeatNvm_SetMaxCountHours( hh_max_counts );
            FeatNvm_SetMinCountHours( hh_min_counts );
            FeatNvm_SetMaxCountMinutes( mm_max_counts );
            FeatNvm_SetMinCountMinutes( mm_min_counts );
            FeatNvm_Commit();

            LOG( FEAT_LOGGER_LEVEL__INFO, "Calibration state transition from %d to %d.", cal_state, CAL_STATE__DONE );
            cal_state = CAL_STATE__DONE;
            break;

        case CAL_STATE__DONE:
            /* Mark as done */
            cal_status = FEAT_GAUGE_DISP__CAL_OK;
            break;

        case CAL_STATE__COUNT:
        default:
            break;
    }
}

void transition( cal_state_t* current_state, cal_state_t next_state )
{
    if( FeatPushbutton_GetStatus( FEAT_PB_NAME__ENTER ) == FEAT_PB_STATUS__PRESSED )
    {
        while( FeatPushbutton_GetStatusNow( FEAT_PB_NAME__ENTER ) != FEAT_PB_STATUS__RELEASED )
        {
            FeatWDT_Service( 0u );
        }

        LOG( FEAT_LOGGER_LEVEL__INFO, "Calibration state transition from %d to %d.", cal_state, next_state );
        *current_state = next_state;
    }
}

void set_display_counts( uint16_t hour_count, uint16_t minute_count )
{
    /* Set new channel intensity values. */
    XMC_BCCU_CH_SetTargetIntensity( HOURS_CH, hour_count );
    XMC_BCCU_CH_SetTargetIntensity( MINUTES_CH, minute_count );

    /* Transition all BCCU channels to their new intensity values. */
    XMC_BCCU_ConcurrentStartLinearWalk( BCCU0, CHEN_MSK );
}

void adjust_counts(uint16_t* val, int16_t adj_val, uint16_t min, uint16_t max)
{
    uint16_t retval = *val; // Start with the current value

    if (retval < min)
    { 
        // Too low to adjust
        retval = min;
    }
    else if (retval > max)
    { 
        // Too high to adjust
        retval = max;
    }
    else if (adj_val < 0 && (retval - min) < (uint16_t)(-adj_val))
    { 
        // Underflow imminent
        retval = min;
    }
    else if (adj_val > 0 && (max - retval) < (uint16_t)adj_val)
    { 
        // Overflow imminent
        retval = max;
    }
    else
    { 
        // Safe to adjust
        retval = retval + adj_val;
    }

    *val = retval;
}