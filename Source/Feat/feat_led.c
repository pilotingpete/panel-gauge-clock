#include "feat_led.h"

#define LED0 P0_0

/* Port pins output mode configuration */
/* clang-format off */
const XMC_GPIO_CONFIG_t LED_pin_cfg =
{
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    .output_level = 1U
};
/* clang-format on */

static void delay( uint32_t cycles )
{
    while( cycles > 0U )
    {
        __NOP();
        cycles--;
    }
}

void FeatLED_Init( void )
{
    XMC_GPIO_Init( LED0, &LED_pin_cfg );
}

void FeatLED_ToggleLED0( uint16_t dt_ms )
{
    XMC_GPIO_ToggleOutput( LED0 );
}

void FeatLED_BlipLED0( uint16_t dt_ms )
{
    XMC_GPIO_SetOutputHigh( LED0 );
    delay(5000);
    XMC_GPIO_SetOutputLow( LED0 );
}