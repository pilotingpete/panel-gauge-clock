#include <xmc_bccu.h>
#include <xmc_gpio.h>
#include <xmc_scu.h>

#include "feat_led.h"
#include "feat_nvm.h"

#define CHEN_MSK ( 0x10 | 0x20 ) /* Enable Mask for CH 4 and 5. */

#define HOURS_CH BCCU0_CH4
#define HOURS_PIN P0_8
#define MINUTES_CH BCCU0_CH5
#define MINUTES_PIN P0_9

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

void FeatGaugeDisplay_Init( void )
{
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
    static int16_t count = 0;
    static bool count_up = true;

    if( count_up )
    {
        count += 100;

        if( count >= 4095 )
        {
            count = 4095;
            count_up = false;
        }
    }
    else
    {
        count -= 100;

        if( count <= 0 )
        {
            count = 0;
            count_up = true;
        }
    }

    /* Set new channel intensity values. */
    XMC_BCCU_CH_SetTargetIntensity( HOURS_CH, count );
    XMC_BCCU_CH_SetTargetIntensity( MINUTES_CH, 4095u - count );

    /* Transition all BCCU channels to their new intensity values. */
    XMC_BCCU_ConcurrentStartLinearWalk( BCCU0, CHEN_MSK );
}
