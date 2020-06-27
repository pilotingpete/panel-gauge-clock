#include "feat_led.h"

#include <xmc_gpio.h>

#define LED0 P0_0

/* Port pins output mode configuration */
/* clang-format off */
const XMC_GPIO_CONFIG_t LED_pin_cfg =
{
    .mode = XMC_GPIO_MODE_OUTPUT_PUSH_PULL,
    .output_level = 1U
};
/* clang-format on */

void FeatLED_Init( void )
{
    XMC_GPIO_Init( LED0, &LED_pin_cfg );
}

void FeatLED_ToggleLED0( void )
{
    XMC_GPIO_ToggleOutput( LED0 );
}