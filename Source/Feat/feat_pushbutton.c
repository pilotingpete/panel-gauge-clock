#include "feat_pushbutton.h"

#include "feat_logger.h"

/* Pushbutton configuration typedef */
typedef struct
{
    feat_pushbutton_name_t name;                  /**< Enum name to identify the pushbutton */
    XMC_GPIO_PORT_t *const port;                  /**< Physical port the pushbutton pin is located */
    const uint8_t pin;                            /**< Physical pin the pushbutton is connected to */
    feat_pushbutton_status_t status;              /**< Pushbutton physical status */
    XMC_GPIO_MODE_t mode;                         /**< Defines the direction and characteristics of a pin */
    XMC_GPIO_INPUT_HYSTERESIS_t input_hysteresis; /**< Defines input pad hysteresis of a pin */
    XMC_GPIO_OUTPUT_LEVEL_t output_level;         /**< Defines output level of a pin */
} pushbutton_t;

/* An array of typedef declaring all pushbuttons in the system. */
/* clang-format off */
static pushbutton_t pb_cfg[ FEAT_PB_NAME__SIZE ] =
{ /*  Name,                 Port,          Pin, Mode,                               Input Hysteresis,                   Output Level                */
    { FEAT_PB_NAME__INCR,   XMC_GPIO_PORT2, 0u, XMC_GPIO_MODE_INPUT_INVERTED_PULL_UP, XMC_GPIO_INPUT_HYSTERESIS_STANDARD, XMC_GPIO_OUTPUT_LEVEL_HIGH },
    { FEAT_PB_NAME__DECR,   XMC_GPIO_PORT2, 1u, XMC_GPIO_MODE_INPUT_INVERTED_PULL_UP, XMC_GPIO_INPUT_HYSTERESIS_STANDARD, XMC_GPIO_OUTPUT_LEVEL_HIGH },
    { FEAT_PB_NAME__ENTER,  XMC_GPIO_PORT2, 2u, XMC_GPIO_MODE_INPUT_INVERTED_PULL_UP, XMC_GPIO_INPUT_HYSTERESIS_STANDARD, XMC_GPIO_OUTPUT_LEVEL_HIGH },
};
/* clang-format on */

void FeatPushbutton_Init( void )
{
    for( feat_pushbutton_name_t pb = 0; pb < FEAT_PB_NAME__SIZE; pb++ )
    {
        if( pb == pb_cfg[ pb ].name )
        {
            const XMC_GPIO_CONFIG_t cfg = { pb_cfg[ pb ].mode, pb_cfg[ pb ].input_hysteresis, pb_cfg[ pb ].output_level };
            XMC_GPIO_Init( pb_cfg[ pb ].port, pb_cfg[ pb ].pin, &cfg );
        }
        else
        {
            LOG( FEAT_LOGGER_LEVEL__ERROR, "Pushbutton configuration to enum mismatch." );
        }
    }
}

void FeatPushbutton_Proc( uint16_t dt_ms )
{
    static uint16_t held_tmr[ FEAT_PB_NAME__SIZE ] = { 0 };
    const uint16_t debounce_ms = 30; /* Milliseconds to debounce a pushbutton */
    const uint16_t hold_ms = 3000;   /* Milliseconds to register a pushbutton hold. */

    for( feat_pushbutton_name_t pb = 0; pb < FEAT_PB_NAME__SIZE; pb++ )
    {
        if( pb == pb_cfg[ pb ].name )
        {
            if( XMC_GPIO_GetInput( pb_cfg[ pb ].port, pb_cfg[ pb ].pin ) )
            { /* If the pushbutton is pressed */

                /* Add the time delta and clamp. */
                held_tmr[ pb ] += held_tmr[ pb ] < 65535u ? dt_ms : 0;

                /* Set the status based on how long the PB has been held. */
                if( held_tmr[ pb ] >= hold_ms )
                {
                    pb_cfg[ pb ].status = FEAT_PB_STATUS__HELD;
                }
                else if( held_tmr[ pb ] >= debounce_ms )
                {
                    pb_cfg[ pb ].status = FEAT_PB_STATUS__PRESSED;
                }
                else
                {
                    /* No action */
                }
            }
            else
            { /* Pushbutton is released. */
                /* Clear the timer, set released status. */
                held_tmr[ pb ] = 0;
                pb_cfg[ pb ].status = FEAT_PB_STATUS__RELEASED;
            }
        }
        else
        {
            LOG( FEAT_LOGGER_LEVEL__ERROR, "Pushbutton configuration to enum mismatch." );
        }
    }
}

feat_pushbutton_status_t FeatPushbutton_GetStatus( feat_pushbutton_name_t pb_name )
{
    feat_pushbutton_status_t retval = FEAT_PB_STATUS__SIZE;

    if( pb_name == pb_cfg[ pb_name ].name )
    {
        retval = pb_cfg[ pb_name ].status;
    }
    else
    {
        LOG( FEAT_LOGGER_LEVEL__ERROR, "Pushbutton configuration to enum mismatch." );
    }

    return retval;
}

feat_pushbutton_status_t FeatPushbutton_GetStatusNow( feat_pushbutton_name_t pb_name )
{
    feat_pushbutton_status_t retval = FEAT_PB_STATUS__RELEASED;

    if( pb_name == pb_cfg[ pb_name ].name )
    {
        if( XMC_GPIO_GetInput( pb_cfg[ pb_name ].port, pb_cfg[ pb_name ].pin ) )
        { /* If the pushbutton is pressed */
            retval = FEAT_PB_STATUS__PRESSED;
        }
    }
    else
    {
        LOG( FEAT_LOGGER_LEVEL__ERROR, "Pushbutton configuration to enum mismatch." );
    }

    return retval;
}